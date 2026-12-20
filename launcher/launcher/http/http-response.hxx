// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <optional>
#include <ostream>
#include <string>
#include <utility>

#include <launcher/http/http-types.hxx>

namespace launcher
{
  // HTTP response. A default-constructed response is empty, with status 0.
  //
  class http_response
  {
  public:
    http_status status;
    http_version version;
    std::string reason;
    http_headers headers;
    std::optional<std::string> body;

    http_response ();

    bool
    is_redirection () const noexcept
    {
      return status_code () >= 300 && status_code () < 400;
    }

    // Return true for a client or server error.
    //
    bool
    is_error () const noexcept
    {
      return status_code () >= 400;
    }

    std::uint16_t
    status_code () const noexcept
    {
      return static_cast<std::uint16_t> (status);
    }

    std::optional<std::string>
    get_header (const std::string& name) const
    {
      return headers.get (name);
    }

    std::optional<std::string>
    location () const
    {
      return get_header ("Location");
    }
  };
}
