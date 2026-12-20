// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <cstdint>

namespace launcher
{
  // GitHub REST API endpoint URLs, for example:
  //
  // https://api.github.com/repos/<owner>/<repo>/releases
  //
  // Note that the arguments are used as is, without encoding.
  //
  class github_endpoint
  {
  public:
    static constexpr const char* api_host = "api.github.com";
    static constexpr const char* api_base = "https://api.github.com";

    static std::string
    repo_releases (const std::string& owner, const std::string& repo);

    // Note that the latest release is never a draft or a pre-release.
    //
    static std::string
    repo_release_latest (const std::string& owner, const std::string& repo);
  };
}
