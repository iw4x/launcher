// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/download/download-manager.hxx>

#include <algorithm>
#include <chrono>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/steady_timer.hpp>

using namespace std;

namespace launcher
{
  // Interval at which download_all() checks for finished tasks and starts the
  // next ones.
  //
  constexpr chrono::milliseconds reap_interval {50};

  download_manager::
  download_manager (boost::asio::io_context& c,
                    size_t m,
                    const http_client_traits& t)
    : ioc_ (c),
      max_parallel_ (m),
      traits_ (t)
  {
  }

  shared_ptr<launcher::download_task>
  download_manager::add_task (download_request r)
  {
    auto t (make_shared<launcher::download_task> (move (r)));
    tasks_.push_back (t);
    return t;
  }

  size_t
  download_manager::failed_count () const
  {
    size_t c (0);
    for (const auto& t : tasks_)
      if (t->failed ())
        ++c;
    return c;
  }

  boost::asio::awaitable<void>
  download_manager::download_all ()
  {
    if (tasks_.empty ())
      co_return;

    auto s (tasks_);

    vector<shared_ptr<launcher::download_task>> a;
    size_t i (0);

    // Start the first max_parallel tasks, skipping the finished ones.
    //
    while (i < s.size () && a.size () < max_parallel_)
    {
      auto t (s[i++]);

      if (t->completed () || t->failed ())
        continue;

      a.push_back (t);

      boost::asio::co_spawn (
          ioc_,
          this->download_task (t),
          boost::asio::detached);
    }

    // Keep starting tasks as the active ones finish until nothing is left.
    //
    // @@ We poll since the tasks don't notify us when they finish.
    //
    while (!a.empty () || i < s.size ())
    {
      // Drop the finished tasks from the active set.
      //
      a.erase (remove_if (a.begin (), a.end (), [] (const auto& t)
      {
        return t->completed () || t->failed ();
      }), a.end ());

      // As above.
      //
      while (i < s.size () && a.size () < max_parallel_)
      {
        auto t (s[i++]);

        if (t->completed () || t->failed ())
          continue;

        a.push_back (t);

        boost::asio::co_spawn (
            ioc_,
            this->download_task (t),
            boost::asio::detached);
      }

      boost::asio::steady_timer tm (ioc_, reap_interval);
      co_await tm.async_wait (boost::asio::use_awaitable);
    }
  }

  boost::asio::awaitable<void>
  download_manager::download_task (shared_ptr<launcher::download_task> t)
  {
    if (!t->request.valid ())
    {
      t->set_state (download_state::failed);
      co_return;
    }

    // Override the client timeouts with the request ones.
    //
    http_client_traits tr (traits_);
    tr.connect_timeout = chrono::duration_cast<chrono::milliseconds> (t->request.connect_timeout);
    tr.request_timeout = chrono::duration_cast<chrono::milliseconds> (t->request.transfer_timeout);
    tr.follow_redirects = true;

    http_client c (ioc_, tr);

    optional<uint64_t> r;

    // See if there is a partial target that we can resume.
    //
    if (fs::exists (t->request.target))
    {
      error_code ec;
      uint64_t s (fs::file_size (t->request.target, ec));

      if (!ec && s > 0)
      {
        r = s;
        t->update_progress (s, t->request.expected_size.value_or (0));
      }
    }

    for (size_t i (0); i < t->request.urls.size (); ++i)
    {
      const auto& u (t->request.urls[i]);

      try
      {
        auto cb ([t] (uint64_t tx, uint64_t tot)
        {
          t->update_progress (tx, tot);
        });

        uint64_t b (
          co_await c.download (u,
                               t->request.target,
                               cb,
                               r));

        t->update_progress (b, b);
        t->set_state (download_state::completed);
        break;
      }
      catch (const http_status_error& e)
      {
        // If the server can't satisfy the range that we resume from, then
        // the partial target is either corrupt or already complete. Either
        // way, remove it and download from this URL again from scratch.
        //
        if (e.status () == http_status::range_not_satisfiable && r)
        {
          error_code ec;
          fs::remove (t->request.target, ec);
          r = nullopt;

          --i; // Retry the same URL.
          continue;
        }

        if (i == t->request.urls.size () - 1)
        {
          t->set_state (download_state::failed);
        }
        else
        {
          if (fs::exists (t->request.target))
          {
            error_code ec;
            uint64_t s (fs::file_size (t->request.target, ec));

            if (!ec && s > 0)
              r = s;
          }
        }
      }
      catch (const exception&)
      {
        // Fail if this was the last URL.
        //
        if (i == t->request.urls.size () - 1)
        {
          t->set_state (download_state::failed);
        }
        else
        {
          // Otherwise, resume from whatever the failed attempt managed to
          // write.
          //
          if (fs::exists (t->request.target))
          {
            error_code ec;
            uint64_t s (fs::file_size (t->request.target, ec));

            if (!ec && s > 0)
              r = s;
          }
        }
      }
    }
  }
}
