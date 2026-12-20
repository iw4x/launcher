// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <map>
#include <cstdint>

namespace launcher
{
  // GitHub API request, built up with the with_*() functions.
  //
  struct github_request
  {
    enum class method_type
    {
      get,
      post,
      put,
      patch,
      delete_
    };

    method_type method;
    std::string endpoint; // See github_endpoint.
    std::map<std::string, std::string> query_params;

    github_request (method_type m, std::string ep);

    // Note that the key and the value are used as is, without encoding.
    //
    github_request&
    with_query (std::string key, std::string value);

    github_request&
    with_per_page (std::uint32_t n);

    // Return the endpoint with the query parameters appended.
    //
    std::string
    url () const;
  };
}
