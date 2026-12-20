// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace launcher
{
  // State of a download task.
  //
  enum class download_state
  {
    pending,     // Not finished yet.
    completed,   // Downloaded successfully.
    failed       // Failed.
  };

  // Progress of a download. The total is 0 if it is not known (for example,
  // if the server didn't send the content length).
  //
  struct download_progress
  {
    std::uint64_t total_bytes {0};
    std::uint64_t downloaded_bytes {0};
  };
}
