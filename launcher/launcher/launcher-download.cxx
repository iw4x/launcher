// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-download.hxx>

using namespace std;

namespace launcher
{
  download_coordinator::
  download_coordinator (asio::io_context& c, size_t n, const http_client_traits& t)
    : manager_ (c, n, t)
  {
  }

  shared_ptr<download_coordinator::task_type> download_coordinator::
  queue_download (request_type r)
  {
    return manager_.add_task (move (r));
  }

  size_t download_coordinator::
  failed_count () const
  {
    return manager_.failed_count ();
  }

  asio::awaitable<void> download_coordinator::
  execute_all ()
  {
    co_await manager_.download_all ();
    co_return;
  }
}
