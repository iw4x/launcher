// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <filesystem>

namespace launcher
{
  namespace fs = std::filesystem;

  // Kind of manifest, which determines the fields that we parse.
  //
  enum class manifest_format
  {
    update,     // Archives and files.
    dlc         // Files only.
  };
}
