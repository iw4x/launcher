// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace launcher
{
  // Entities of the GitHub REST API, with the subset of the JSON fields that
  // we use. Note that the parsers (see github_api_traits) only set the
  // fields present in the JSON object.
  //

  // User or organization.
  //
  struct github_user
  {
    std::string login;
    std::uint64_t id;
    std::string node_id;
    std::string avatar_url;
    std::string html_url;
    std::string type; // User or Organization.
  };

  // Release asset.
  //
  struct github_asset
  {
    std::uint64_t id;
    std::string node_id;
    std::string name;
    std::string label;
    std::string content_type;
    std::string state; // uploaded or open.
    std::uint64_t size;
    std::uint64_t download_count;
    std::string browser_download_url;
    std::string url; // API URL, see browser_download_url for the file.
  };

  // Release.
  //
  struct github_release
  {
    using user_type = github_user;
    using asset_type = github_asset;

    std::uint64_t id;
    std::string node_id;
    std::string tag_name;
    std::string target_commitish;
    std::string name;
    std::string body; // Description in Markdown.
    bool draft;
    bool prerelease;
    user_type author;
    std::vector<asset_type> assets;
    std::string html_url;
    std::string tarball_url;
    std::string zipball_url;
  };
}
