// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/manifest/manifest.hxx>

#include <boost/asio.hpp>

#include <string>
#include <filesystem>
#include <vector>
#include <optional>

namespace launcher
{
  namespace fs = std::filesystem;
  namespace asio = boost::asio;

  // Mapping of the manifest paths to the installation.
  //
  class manifest_coordinator
  {
  public:
    using file_type = manifest_file;
    using archive_type = manifest_archive;

    // Return the path in the installation that the manifest file goes to.
    // We map the paths of earlier manifests and the bare file names to the
    // directories that the clients read them from.
    //
    static fs::path
    resolve_path (const file_type& file,
                  const fs::path& install_dir);

    // As above but for the archive.
    //
    static fs::path
    resolve_path (const archive_type& archive,
                  const fs::path& install_dir);

    // Extract the zip archive into the installation, placing each file the
    // same way as resolve_path(), and return the extracted paths. Throw
    // std::runtime_error on failures.
    //
    static asio::awaitable<std::vector<fs::path>>
    extract_archive (archive_type archive,
                     fs::path archive_path,
                     fs::path install_dir);
  };
}
