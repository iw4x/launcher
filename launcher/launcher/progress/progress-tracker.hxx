// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/progress/progress-types.hxx>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

namespace launcher
{
  // Transfer speed, as an exponentially weighted moving average of the
  // speed between updates.
  //
  class progress_tracker
  {
  public:
    static constexpr float ewma_alpha = 0.2f;
    static constexpr std::chrono::milliseconds min_update_interval {500};

    // Return the value in human-readable form, for example, 1.5 MiB,
    // 1.5 MiB/s, 01m05s. The bar is width characters inside the brackets
    // and bounces a marker while the progress is 0.
    //
    static std::string format_bytes (std::uint64_t bytes);
    static std::string format_speed (float bytes_per_sec);
    static std::string format_duration (int seconds);
    static std::string format_bar (float progress, bool indeterminate, int width,
                                   unsigned frame = 0);

    progress_tracker () = default;

    progress_tracker (const progress_tracker&) = delete;
    progress_tracker& operator= (const progress_tracker&) = delete;

    progress_tracker (progress_tracker&&) = delete;
    progress_tracker& operator= (progress_tracker&&) = delete;

    // Update the speed with the number of bytes transferred so far. Ignore
    // updates that come sooner than min_update_interval after the last one.
    //
    void update (std::uint64_t current_bytes) noexcept;

    float
    speed () const noexcept
    {
      return speed_.load (std::memory_order_relaxed);
    }

  private:
    std::atomic<std::uint64_t> last_bytes_ {0};
    std::atomic<std::uint64_t> last_update_time_ {0};
    std::atomic<float> speed_ {0.0f};
  };
}
