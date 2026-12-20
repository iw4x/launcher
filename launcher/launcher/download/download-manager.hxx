// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>
#include <memory>
#include <cstddef>

#include <boost/asio.hpp>

#include <launcher/http/http-client.hxx>
#include <launcher/download/download-task.hxx>
#include <launcher/download/download-types.hxx>

namespace launcher
{
  // Queue of download tasks performed on the io_context, at most
  // max_parallel at a time.
  //
  class download_manager
  {
  public:
    download_manager (boost::asio::io_context& ioc,
                      std::size_t max_parallel,
                      const http_client_traits& traits);

    download_manager (const download_manager&) = delete;
    download_manager& operator= (const download_manager&) = delete;

    // Tasks.
    //
  public:
    std::shared_ptr<launcher::download_task>
    add_task (download_request req);

    // Progress.
    //
  public:
    std::size_t
    failed_count () const;

    // Download.
    //
  public:
    // Download all the tasks that are not yet finished, in the order that
    // they were added. Note that a failed download doesn't fail the batch:
    // it is reflected in the task and in the counts.
    //
    boost::asio::awaitable<void>
    download_all ();

    // Download the task, trying its URLs in order, and mark it failed if the
    // download fails.
    //
    boost::asio::awaitable<void>
    download_task (std::shared_ptr<launcher::download_task> task);

  private:
    boost::asio::io_context& ioc_;
    std::size_t max_parallel_;
    http_client_traits traits_;
    std::vector<std::shared_ptr<launcher::download_task>> tasks_;
  };
}
