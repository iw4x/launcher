// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/download/download.hxx>
#include <launcher/http/http.hxx>

#include <boost/asio.hpp>

#include <memory>
#include <cstddef>

namespace launcher
{
  namespace asio = boost::asio;

  // Batch of downloads that run in parallel up to a limit.
  //
  class download_coordinator
  {
  public:
    using manager_type = download_manager;
    using task_type = download_task;
    using request_type = download_request;

    download_coordinator (asio::io_context& ioc,
                          std::size_t max_parallel,
                          const http_client_traits& traits);

    download_coordinator (const download_coordinator&) = delete;
    download_coordinator& operator= (const download_coordinator&) = delete;

    // Queue the download and return its task, which only starts with
    // execute_all().
    //
    std::shared_ptr<task_type>
    queue_download (request_type req);

    std::size_t
    failed_count () const;

    // Run the queued tasks, at most max_parallel at a time, and return once
    // they have all finished.
    //
    asio::awaitable<void>
    execute_all ();

  private:
    manager_type manager_;
  };
}
