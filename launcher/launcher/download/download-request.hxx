// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <vector>
#include <chrono>
#include <cstdint>
#include <optional>
#include <filesystem>

namespace launcher
{
  namespace fs = std::filesystem;

  // Request to download a file.
  //
  struct download_request
  {
    // URLs to download from, tried in order until one succeeds.
    //
    std::vector<std::string> urls;

    fs::path target;

    // Size of the file if known, which lets us report the progress of a
    // resumed download before the server tells us the size.
    //
    std::optional<std::uint64_t> expected_size;

    std::chrono::seconds connect_timeout {30};
    std::chrono::seconds transfer_timeout {300};

    // @@ Callers set the name but nothing reads it.
    //
    std::string name;

    // Return true if there is a URL to download from and a target.
    //
    bool
    valid () const;
  };
}
