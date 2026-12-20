// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-steam-proton.hxx>

#include <cerrno>
#include <chrono>
#include <cstdlib>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <boost/asio/steady_timer.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <launcher/launcher-process.hxx>
#include <launcher/launcher-log.hxx>
#include <launcher/shortcut/shortcut-steam.hxx>

using namespace std;
using namespace std::chrono_literals;

namespace launcher
{
  namespace
  {
    // The Companion launcher that the rawfiles release ships in the game
    // directory. It starts the native Steam client with the module that
    // makes Steam friends see IW4x running under Proton as the game being
    // played.
    //
    fs::path
    companion_program (const fs::path& gd)
    {
      return gd / "linux" / "companion";
    }

    bool
    companion_installed (const fs::path& gd)
    {
      error_code ec;
      return fs::is_regular_file (companion_program (gd), ec);
    }

    // Return true if the Companion module is active in the running Steam
    // client. The module holds an exclusive lock on its status file for as
    // long as it runs, so a shared lock is only refused while it does. Anyone
    // can create files in /dev/shm, so we only consider a regular file that
    // we own.
    //
    bool
    companion_active ()
    {
      string p ("/dev/shm/companion." + std::to_string (getuid ()));

      int f (open (p.c_str (), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC));

      if (f == -1)
        return false;

      struct stat s;
      bool r (fstat (f, &s) == 0                 &&
              S_ISREG (s.st_mode)                &&
              s.st_uid == geteuid ()             &&
              flock (f, LOCK_SH | LOCK_NB) != 0  &&
              errno == EWOULDBLOCK);

      close (f);
      return r;
    }
  }

  proton_coordinator::
  proton_coordinator (asio::io_context& c, bool fsr)
    : ioc_ (c),
      manager_ (c, fsr)
  {
  }

  asio::awaitable<optional<proton_coordinator::version_type>> proton_coordinator::
  find_best_version (fs::path sp)
  {
    co_return co_await manager_.find_best_proton (sp);
  }

  proton_coordinator::environment_type proton_coordinator::
  prepare_environment (const fs::path& sp,
                       const version_type& p,
                       uint32_t id)
  {
    return manager_.build_environment (sp, p, id);
  }

  asio::awaitable<bool> proton_coordinator::
  setup_for_launch (environment_type e,
                    fs::path gd,
                    fs::path ld)
  {
    // The game runs in its directory and without steam_appid.txt there its
    // SteamAPI_Init() fails.
    //
    try
    {
      co_await manager_.create_steam_appid (gd, e.appid);
    }
    catch (const exception& ex)
    {
      launcher::log::error (categories::steam{}, "failed to create steam_appid.txt: {}", ex.what ());
      co_return false;
    }

    // Our Steam helper uses the Steam API as well and runs in the launcher
    // directory.
    //
    try
    {
      co_await manager_.create_steam_appid (ld, e.appid);
    }
    catch (const exception& ex)
    {
      // Without it only the probe below fails, so we carry on.
      //
      launcher::log::warning (categories::steam{},
                              "failed to create steam_appid.txt in launcher directory: {}",
                              ex.what ());
    }

    // The helper initializes the Steam API through Proton, which only
    // succeeds if Proton works and Steam is running.
    //
    fs::path h (gd / steam_helper_probe);

    if (!fs::exists (h))
    {
      launcher::log::warning (categories::steam{},
                              "steam helper not found at {}, assuming Steam is not running",
                              h.string ());
      co_return false;
    }

    auto r (co_await manager_.run_ghost_process (e, h));

    if (r == ghost_result::steam_running)
    {
      co_return true;
    }
    else if (r == ghost_result::steam_not_running)
    {
      co_return false;
    }
    else
    {
      launcher::log::error (categories::steam{}, "failed to check steam status");
      co_return false;
    }
  }

  asio::awaitable<bool> proton_coordinator::
  launch (environment_type e,
          fs::path x,
          vector<string> as)
  {
    co_return co_await manager_.launch_through_proton (e, x, as);
  }

  asio::awaitable<bool> proton_coordinator::
  complete_launch (fs::path sp,
                   fs::path x,
                   uint32_t id,
                   vector<string> as)
  {
    auto p (co_await find_best_version (sp));

    if (!p)
    {
      launcher::log::error (categories::steam{}, "no suitable proton version found");
      co_return false;
    }

    auto e (prepare_environment (sp, *p, id));

    fs::path gd (x.parent_path ());
    fs::path ld (fs::current_path ());

    // Note that we never (re)start the Steam that started us (for example,
    // through the library shortcut) since its shutdown would take us down
    // with it.
    //
    bool parent (steam_shortcuts::started_us ());

    // The Steam client only loads the Companion module at startup. So unless
    // it is already active, we (re)start Steam through Companion, which asks
    // a running client to exit first.
    //
    if (companion_installed (gd) && !companion_active ())
    {
      if (parent)
        launcher::log::warning (categories::steam{},
                                "steam started the launcher without companion, so steam friends will not see the game being played");
      else if (!co_await start_steam (gd))
        launcher::log::warning (categories::steam{},
                                "failed to start steam with companion, steam friends will not see the game being played");
    }

    bool r (co_await setup_for_launch (e, gd, ld));

    // The Steam that started us is running, whatever our Steam helper says.
    //
    if (!r && parent)
    {
      launcher::log::warning (categories::steam{},
                              "steam helper did not find the steam that started the launcher, launching anyway");
    }
    else if (!r)
    {
      // Start Steam, which the game requires, and check again.
      //
      if (!co_await start_steam (gd))
      {
        launcher::log::warning (categories::steam{},
                                "failed to start steam. launching anyway, steam features may not work");
      }
      else
      {
        // Give Steam some time to initialize before we check again.
        //
        asio::steady_timer t (ioc_, 5s);
        co_await t.async_wait (asio::use_awaitable);

        co_await setup_for_launch (e, gd, ld);
      }
    }

    co_return co_await launch (e, x, as);
  }

  asio::awaitable<bool> proton_coordinator::
  start_steam (fs::path gd)
  {
    bool c (companion_installed (gd));

    try
    {
      // Find Steam in PATH, the same way as Companion does.
      //
      if (c)
        start_detached (companion_program (gd).string (), {"--steam"});
      else
        start_detached ("steam", {});

      if (!c)
      {
        // Give the client a moment to start. Note that it takes longer to
        // initialize, which the caller waits for.
        //
        asio::steady_timer t (ioc_, 3s);
        co_await t.async_wait (asio::use_awaitable);

        co_return true;
      }

      // Companion waits up to two minutes for a running client to exit
      // before it starts it again with the module. Wait for the module to
      // become active, allowing some more time for the client to start.
      //
      auto d (chrono::steady_clock::now () + 180s);

      for (asio::steady_timer t (ioc_); !companion_active (); )
      {
        if (chrono::steady_clock::now () >= d)
        {
          launcher::log::error (categories::steam{},
                                "companion did not become active in steam");
          co_return false;
        }

        t.expires_after (500ms);
        co_await t.async_wait (asio::use_awaitable);
      }

      launcher::log::info (categories::steam{}, "companion is active in steam");
      co_return true;
    }
    catch (const exception& ex)
    {
      launcher::log::error (categories::steam{}, "failed to start steam: {}", ex.what ());
      co_return false;
    }
  }
}
