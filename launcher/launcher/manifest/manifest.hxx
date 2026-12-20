// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/manifest/manifest-types.hxx>

#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <utility>
#include <stdexcept>

#include <boost/json/value.hpp>

namespace launcher
{
  namespace json = boost::json;

  // Hash value in hex, as in the manifest.
  //
  struct hash
  {
    std::string value;

    hash () = default;

    explicit hash (std::string v)
      : value (std::move (v)) {}
  };

  // File entry in a manifest.
  //
  struct manifest_file
  {
    using size_type = std::uint64_t;

    launcher::hash hash;
    size_type size;
    std::string path;                        // Relative to the installation.
    std::optional<std::string> asset_name;
    std::optional<std::string> archive_name; // Archive that contains it.

    manifest_file () : size (0) {}

    bool
    empty () const noexcept
    {
      return path.empty ();
    }
  };

  // Archive entry in a manifest.
  //
  struct manifest_archive
  {
    using size_type = std::uint64_t;

    launcher::hash hash;
    size_type size;
    std::string name;
    std::string url;
    std::vector<manifest_file> files;

    // Paths of the files in the archive that we don't install.
    //
    std::vector<std::string> exclude;

    // Files to install under another name, as pairs of the path in the
    // archive and the path to install it as.
    //
    std::vector<std::pair<std::string, std::string>> rename;

    manifest_archive ()
      : size (0) {}

    bool
    empty () const noexcept
    {
      return name.empty ();
    }
  };

  // Manifest of the files to install, either individually or from
  // archives, in the JSON format:
  //
  // {
  //   "archives": [{"name": ..., "url": ..., "size": ..., "blake3": ...}],
  //   "files": [{"path": ..., "size": ..., "blake3": ...,
  //              "asset_name": ..., "archive": ...}]
  // }
  //
  // Where a DLC manifest has no archives and its files no archive. Note that
  // parsing skips entries of the wrong type as well as files without a path
  // and archives without a name.
  //
  class manifest
  {
  public:
    manifest_format kind;
    std::vector<manifest_archive> archives;
    std::vector<manifest_file> files;

    manifest () : kind (manifest_format::update) {}

    // Parse the manifest. Throw std::runtime_error if it is not valid JSON
    // or not an object.
    //
    explicit
    manifest (const std::string& json_str,
              manifest_format k = manifest_format::update);

    // Copy each file with an archive name into the files of that archive.
    //
    void
    link_files ();

  private:
    void
    parse_update (const json::object&);

    void
    parse_dlc (const json::object&);
  };
}
