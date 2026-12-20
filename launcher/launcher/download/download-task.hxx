// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <atomic>
#include <functional>

#include <launcher/download/download-request.hxx>
#include <launcher/download/download-types.hxx>

namespace launcher
{
  // Download of a single request, shared between the manager that performs
  // it and the code that observes it.
  //
  class download_task
  {
  public:
    using progress_callback = std::function<void (const download_progress&)>;

  public:
    explicit
    download_task (download_request req);

  public:
    download_request request;
    download_progress progress;

    progress_callback on_progress;

    std::atomic<download_state> state {download_state::pending};

  public:
    void
    set_state (download_state new_state);

    // Set the byte counts and call on_progress. A total of 0 means unknown,
    // in which case we keep the last known total.
    //
    void
    update_progress (std::uint64_t downloaded, std::uint64_t total = 0);

    bool
    completed () const;

    bool
    failed () const;
  };
}
