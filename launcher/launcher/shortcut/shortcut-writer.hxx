// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <optional>

#include <launcher/shortcut/shortcut-types.hxx>

namespace launcher
{
  namespace fs = std::filesystem;

  // Shortcut in the application menu. On Windows it is a .lnk file in the
  // Start menu's IW4x folder and on Linux a desktop entry in
  // $XDG_DATA_HOME/applications/.
  //
  // Note that we don't put shortcuts on the desktop.
  //
  class shortcut_writer
  {
  public:
    // Return the directory of the shortcuts if we can determine it and
    // nullopt otherwise.
    //
    static std::optional<fs::path>
    directory ();

    // Return the path of the shortcut's file (see directory()).
    //
    static std::optional<fs::path>
    location (const shortcut_spec&);

    // Write the shortcut unless the existing file already matches it.
    // Return true if we wrote it. Throw std::runtime_error on failures.
    //
    static bool
    write (const shortcut_spec&);
  };
}
