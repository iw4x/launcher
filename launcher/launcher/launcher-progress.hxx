// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/progress/progress.hxx>

#include <boost/asio.hpp>

#include <string>
#include <functional>
#include <vector>

namespace launcher
{
  namespace asio = boost::asio;

  // Terminal display of the launcher's transfers and messages.
  //
  class progress_coordinator
  {
  public:
    using manager_type = progress_manager;
    using entry_type = progress_entry;
    using metrics_type = progress_metrics;

    explicit
    progress_coordinator (asio::io_context& ioc);

    progress_coordinator (const progress_coordinator&) = delete;
    progress_coordinator& operator= (const progress_coordinator&) = delete;

    // Start drawing the display, which the update and render loops then
    // refresh on the io_context. Starting a running display does nothing.
    //
    void
    start ();

    // Stop the loops and restore the terminal. Stopping a stopped display
    // does nothing.
    //
    asio::awaitable<void>
    stop ();

    bool
    running () const noexcept;

    // Add a progress bar with the label and return its entry, which
    // update_progress() takes.
    //
    std::shared_ptr<entry_type>
    add_entry (std::string label);

    void
    remove_entry (std::shared_ptr<entry_type> entry);

    // Set the bytes transferred so far and the total of the entry, which
    // also updates its speed. The entry is completed once it reaches a
    // non-zero total.
    //
    void
    update_progress (std::shared_ptr<entry_type> entry,
                     std::uint64_t current_bytes,
                     std::uint64_t total_bytes);

    // Show the message in a box over the progress, which we use for what the
    // user has to notice.
    //
    void
    show_dialog (std::string title, std::string message);

    void
    hide_dialog ();

  private:
    manager_type manager_;
  };
}
