// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <cstdint>
#include <cstddef>
#include <chrono>
#include <atomic>

namespace launcher
{
  enum class progress_state
  {
    idle,
    active,
    completed
  };

  using time_point = std::chrono::steady_clock::time_point;

  // Progress of a transfer, which the transfer updates while the progress
  // manager reads it.
  //
  struct progress_metrics
  {
    std::atomic<std::uint64_t> total_bytes {0};
    std::atomic<std::uint64_t> current_bytes {0};
    std::atomic<std::uint64_t> completed_items {0};
    std::atomic<std::uint64_t> total_items {0};
    std::atomic<float> speed {0.0f};  // Bytes per second.
    std::atomic<progress_state> state {progress_state::idle};

    progress_metrics () = default;

    progress_metrics (const progress_metrics&) = delete;
    progress_metrics& operator= (const progress_metrics&) = delete;
  };

  // Copy of the progress metrics at some point in time, for rendering.
  //
  // Note that the copy is not atomic as a whole, so the values can be from
  // slightly different times.
  //
  struct progress_snapshot
  {
    std::uint64_t total_bytes;
    std::uint64_t current_bytes;
    std::uint64_t completed_items;
    std::uint64_t total_items;
    float speed;
    progress_state state;
    time_point timestamp;

    progress_snapshot () = default;

    explicit
    progress_snapshot (const progress_metrics& m)
      : total_bytes (m.total_bytes.load (std::memory_order_relaxed)),
        current_bytes (m.current_bytes.load (std::memory_order_relaxed)),
        completed_items (m.completed_items.load (std::memory_order_relaxed)),
        total_items (m.total_items.load (std::memory_order_relaxed)),
        speed (m.speed.load (std::memory_order_relaxed)),
        state (m.state.load (std::memory_order_relaxed)),
        timestamp (std::chrono::steady_clock::now ())
    {
    }

    // Return the ratio from 0 to 1 or 0 if the total is unknown.
    //
    float
    progress_ratio () const noexcept
    {
      if (total_bytes == 0)
        return 0.0f;
      return static_cast<float>(current_bytes) / static_cast<float>(total_bytes);
    }

    // Return the estimated number of seconds left or 0 if unknown.
    //
    int
    eta_seconds () const noexcept
    {
      if (speed <= 0.0f)
        return 0;

      if (total_bytes <= current_bytes)
        return 0;

      return static_cast<int>((total_bytes - current_bytes) / speed);
    }
  };
}
