// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-update.hxx>

#include <atomic>
#include <sstream>
#include <stdexcept>

#include <launcher/version.hxx>

using namespace std;

namespace launcher
{
  update_coordinator::
  update_coordinator (asio::io_context& c)
    : discovery_ (c),
      installer_ (c)
  {
  }

  void update_coordinator::
  set_current_version (const version_type& v)
  {
    current_version_ = v;
  }

  void update_coordinator::
  set_include_prerelease (bool i)
  {
    discovery_.set_include_prerelease (i);
  }

  void update_coordinator::
  set_progress_coordinator (progress_coordinator* p)
  {
    progress_coord_ = p;
  }

  asio::awaitable<update_status> update_coordinator::
  check_for_updates ()
  {
    try
    {
      last_update_info_ = co_await discovery_.check_for_update (
        owner_, repo_, current_version_);

      if (last_update_info_.empty ())
        co_return update_status::up_to_date;

      co_return update_status::update_available;
    }
    catch (const exception&)
    {
      co_return update_status::check_failed;
    }
  }

  asio::awaitable<update_result> update_coordinator::
  install_update (info_type i)
  {
    if (i.empty () || i.asset_url.empty ())
    {
      update_result r;
      r.error_message = "invalid update info";
      co_return r;
    }

    // Show the download as a progress entry. Note that the installer reports
    // the ratio, which we turn into bytes with the asset size.
    //
    shared_ptr<progress_entry> e;

    if (progress_coord_ != nullptr)
    {
      e = progress_coord_->add_entry (i.asset_name);
      e->metrics ().total_bytes.store (i.asset_size, memory_order_relaxed);

      installer_.set_progress_callback (
        [this, e] (double p)
      {
        uint64_t c (static_cast<uint64_t> (
          p * e->metrics ().total_bytes.load (memory_order_relaxed)));

        progress_coord_->update_progress (
          e,
          c,
          e->metrics ().total_bytes.load (memory_order_relaxed));
      });
    }

    auto r (co_await installer_.install (i));

    if (e && progress_coord_ != nullptr)
      progress_coord_->remove_entry (e);

    if (r.success)
      last_installed_path_ = r.installed_path;

    co_return r;
  }

  bool update_coordinator::
  restart (const vector<string>& args)
  {
    // The installer moves the running executable to its .backup, so we
    // restart through the path that it installed the update at.
    //
    fs::path t;
    if (!last_installed_path_.empty () && fs::exists (last_installed_path_))
      t = last_installed_path_;
    else
      t = installer_type::current_executable_path ();

    return installer_.schedule_restart (t, args);
  }

  const update_coordinator::info_type& update_coordinator::
  last_update_info () const noexcept
  {
    return last_update_info_;
  }

  update_coordinator::discovery_type& update_coordinator::
  discovery () noexcept
  {
    return discovery_;
  }

  unique_ptr<update_coordinator>
  make_update_coordinator (asio::io_context& c)
  {
    auto uc (make_unique<update_coordinator> (c));

    launcher_version v;
    v.major = LAUNCHER_VERSION_MAJOR;
    v.minor = LAUNCHER_VERSION_MINOR;
    v.patch = LAUNCHER_VERSION_PATCH;

    // The pre-release and snapshot parts only come with the version string.
    //
    auto p (parse_launcher_version (LAUNCHER_VERSION_STR));
    if (p)
    {
      v.pre_release = p->pre_release;
      v.snapshot_sn = p->snapshot_sn;
      v.snapshot_id = p->snapshot_id;
    }

    // The version string is the project version, which leaves the revision
    // out.
    //
    v.revision = LAUNCHER_REVISION;

    uc->set_current_version (v);
    return uc;
  }
}
