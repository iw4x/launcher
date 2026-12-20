// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <map>
#include <optional>
#include <vector>
#include <functional>

#include <boost/asio.hpp>
#include <boost/json.hpp>

#include <launcher/http/http-client.hxx>

#include <launcher/github/github-types.hxx>
#include <launcher/github/github-endpoint.hxx>
#include <launcher/github/github-request.hxx>

namespace launcher
{
  namespace asio = boost::asio;
  namespace json = boost::json;

  // Rate limit as reported in the x-ratelimit-* response headers.
  //
  struct github_rate_limit
  {
    std::uint32_t limit;       // Requests per window.
    std::uint32_t remaining;   // Requests left in the window.
    std::uint64_t reset;       // End of the window as a UNIX time.
    std::uint32_t used;        // Requests made in the window.

    github_rate_limit ();

    // Return true if there are no requests left.
    //
    bool
    is_exceeded () const;

    // Return the number of seconds until the end of the window or 0 if it
    // has already ended.
    //
    std::uint64_t
    seconds_until_reset () const;
  };

  // GitHub API response.
  //
  struct github_response
  {
    unsigned status_code; // 0 if the request itself failed.
    std::string body;
    std::map<std::string, std::string> headers; // Names in lower case.
    std::optional<std::string> error_message;
    std::optional<github_rate_limit> rate_limit;

    // Return true if the status is 2xx.
    //
    bool
    success () const;

    // Return true if the status is 403 or 429.
    //
    // Note that GitHub responds with 403 to exceeding the primary rate limit
    // and with 403 or 429 to exceeding a secondary one, but 403 can also
    // mean that the request is forbidden for other reasons.
    //
    bool
    is_rate_limited () const;
  };

  // Entity types and their JSON conversion.
  //
  // Note that the parse functions return a default entity if the value is
  // not an object (or an empty vector if not an array) and throw
  // boost::system::system_error if a field has a wrong type.
  //
  struct github_api_traits
  {
    using request_type = github_request;
    using response_type = github_response;
    using endpoint_type = github_endpoint;

    using user_type = github_user;
    using release_type = github_release;
    using asset_type = github_asset;

    static user_type
    parse_user (const json::value& jv);

    static release_type
    parse_release (const json::value& jv);

    static asset_type
    parse_asset (const json::value& jv);

    static std::vector<release_type>
    parse_releases (const json::value& jv);

    // Return the User-Agent header value, which GitHub requires.
    //
    static std::string
    user_agent ();

    // Return the X-GitHub-Api-Version header value.
    //
    static std::string
    api_version ();
  };

  // GitHub REST API client.
  //
  // The client waits out the rate limit: before a request if the previous
  // response exhausted it, and after a rate limited response, in which case
  // it retries the request once.
  //
  // The get_*() functions throw std::runtime_error with the GitHub error
  // message if the request fails.
  //
  class github_api
  {
  public:
    using traits_type = github_api_traits;
    using request_type = traits_type::request_type;
    using response_type = traits_type::response_type;
    using endpoint_type = traits_type::endpoint_type;

    using user_type = traits_type::user_type;
    using release_type = traits_type::release_type;
    using asset_type = traits_type::asset_type;

  public:
    explicit
    github_api (asio::io_context& ioc);

    github_api (const github_api&) = delete;
    github_api& operator= (const github_api&) = delete;

    void
    set_proxy (std::string proxy_url);

    // Called every second while we wait out the rate limit.
    //
    using progress_callback_type =
      std::function<void (const std::string& message, std::uint64_t seconds_remaining)>;

    void
    set_progress_callback (progress_callback_type callback);

    // Perform the request and return the response. Note that a failed
    // request is reported in the response (see github_response for details).
    //
    asio::awaitable<response_type>
    execute (request_type request);

    // Requests.
    //
  public:
    asio::awaitable<std::vector<release_type>>
    get_releases (std::string owner,
                  std::string repo,
                  std::optional<std::uint32_t> per_page = std::nullopt);

    // Note that the latest release is never a draft or a pre-release.
    //
    asio::awaitable<release_type>
    get_latest_release (std::string owner,
                        std::string repo);

  private:
    asio::io_context& ioc_;
    http_client_traits traits_;
    std::optional<http_client> client_;
    std::optional<github_rate_limit> last_rate_limit_;
    progress_callback_type progress_callback_;

    // Return the HTTP client, creating it if necessary.
    //
    http_client&
    ensure_client ();

    response_type
    to_github_response (const http_response& r) const;

    // Add the headers that GitHub expects, unless already present.
    //
    void
    add_default_headers (http_request& req) const;

    // Return the rate limit if the headers contain any of the x-ratelimit-*
    // headers.
    //
    static std::optional<github_rate_limit>
    extract_rate_limit (const std::map<std::string, std::string>& headers);

    // Wait until the end of the window if the rate limit is exceeded.
    //
    asio::awaitable<void>
    handle_rate_limit (github_rate_limit);
  };
}
