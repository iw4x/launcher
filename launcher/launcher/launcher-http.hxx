// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/http/http.hxx>

#include <boost/asio.hpp>

#include <string>

namespace launcher
{
  namespace asio = boost::asio;

  // HTTP requests that treat an error status as a failure.
  //
  class http_coordinator
  {
  public:
    using client_type = http_client;
    using response_type = http_response;

    explicit
    http_coordinator (asio::io_context& ioc);
    http_coordinator (asio::io_context& ioc, const http_client_traits& traits);

    http_coordinator (const http_coordinator&) = delete;
    http_coordinator& operator = (const http_coordinator&) = delete;

    // Issue the GET request and return the response body, which is empty if
    // the response has none. Throw std::runtime_error if the response has an
    // error status and the client's exceptions if the request fails.
    //
    asio::awaitable<std::string>
    get (std::string url);

  private:
    client_type client_;
  };
}
