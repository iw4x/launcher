// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/github/github-api.hxx>

#include <stdexcept>
#include <algorithm>
#include <cctype>
#include <chrono>

#include <launcher/http/http-client.hxx>
#include <launcher/http/http-request.hxx>
#include <launcher/http/http-response.hxx>
#include <launcher/http/http-types.hxx>

using namespace std;

namespace launcher
{
  github_rate_limit::
  github_rate_limit ()
    : limit (0),
      remaining (0),
      reset (0),
      used (0)
  {
  }

  bool github_rate_limit::
  is_exceeded () const
  {
    return remaining == 0;
  }

  uint64_t github_rate_limit::
  seconds_until_reset () const
  {
    // Note that the reset time is a UNIX time, so we need the system clock.
    //
    auto now (chrono::system_clock::now ());
    auto sec (
      chrono::duration_cast<chrono::seconds> (
        now.time_since_epoch ()).count ());
    auto n (static_cast<uint64_t> (sec));

    return reset > n ? reset - n : 0;
  }

  bool github_response::
  success () const
  {
    return status_code >= 200 && status_code < 300;
  }

  bool github_response::
  is_rate_limited () const
  {
    return status_code == 403 || status_code == 429;
  }

  string github_api_traits::
  user_agent ()
  {
    return "iw4x-launcher/1.1";
  }

  string github_api_traits::
  api_version ()
  {
    return "2026-03-10";
  }

  github_api_traits::user_type github_api_traits::
  parse_user (const json::value& v)
  {
    user_type u;

    if (v.is_object ())
    {
      const auto& o (v.as_object ());

      if (o.contains ("login"))
        u.login = json::value_to<string> (o.at ("login"));

      if (o.contains ("id"))
        u.id = json::value_to<uint64_t> (o.at ("id"));

      if (o.contains ("node_id"))
        u.node_id = json::value_to<string> (o.at ("node_id"));

      if (o.contains ("avatar_url"))
        u.avatar_url = json::value_to<string> (o.at ("avatar_url"));

      if (o.contains ("html_url"))
        u.html_url = json::value_to<string> (o.at ("html_url"));

      if (o.contains ("type"))
        u.type = json::value_to<string> (o.at ("type"));
    }

    return u;
  }

  github_api_traits::asset_type github_api_traits::
  parse_asset (const json::value& v)
  {
    asset_type a;

    if (v.is_object ())
    {
      const auto& o (v.as_object ());

      if (o.contains ("id"))
        a.id = json::value_to<uint64_t> (o.at ("id"));

      if (o.contains ("node_id"))
        a.node_id = json::value_to<string> (o.at ("node_id"));

      if (o.contains ("name"))
        a.name = json::value_to<string> (o.at ("name"));

      if (o.contains ("label") && !o.at ("label").is_null ())
        a.label = json::value_to<string> (o.at ("label"));

      if (o.contains ("content_type"))
        a.content_type = json::value_to<string> (o.at ("content_type"));

      if (o.contains ("state"))
        a.state = json::value_to<string> (o.at ("state"));

      if (o.contains ("size"))
        a.size = json::value_to<uint64_t> (o.at ("size"));

      if (o.contains ("download_count"))
        a.download_count = json::value_to<uint64_t> (o.at ("download_count"));

      if (o.contains ("browser_download_url"))
        a.browser_download_url = json::value_to<string> (o.at ("browser_download_url"));

      if (o.contains ("url"))
        a.url = json::value_to<string> (o.at ("url"));
    }

    return a;
  }

  github_api_traits::release_type github_api_traits::
  parse_release (const json::value& v)
  {
    release_type r;

    // As above.
    //
    if (v.is_object ())
    {
      const auto& o (v.as_object ());

      if (o.contains ("id"))
        r.id = json::value_to<uint64_t> (o.at ("id"));

      if (o.contains ("node_id"))
        r.node_id = json::value_to<string> (o.at ("node_id"));

      if (o.contains ("tag_name"))
        r.tag_name = json::value_to<string> (o.at ("tag_name"));

      if (o.contains ("target_commitish"))
        r.target_commitish = json::value_to<string> (o.at ("target_commitish"));

      if (o.contains ("name") && !o.at ("name").is_null ())
        r.name = json::value_to<string> (o.at ("name"));

      if (o.contains ("body") && !o.at ("body").is_null ())
        r.body = json::value_to<string> (o.at ("body"));

      if (o.contains ("draft"))
        r.draft = json::value_to<bool> (o.at ("draft"));

      if (o.contains ("prerelease"))
        r.prerelease = json::value_to<bool> (o.at ("prerelease"));

      if (o.contains ("author"))
        r.author = parse_user (o.at ("author"));

      if (o.contains ("html_url"))
        r.html_url = json::value_to<string> (o.at ("html_url"));

      if (o.contains ("tarball_url") && !o.at ("tarball_url").is_null ())
        r.tarball_url = json::value_to<string> (o.at ("tarball_url"));

      if (o.contains ("zipball_url") && !o.at ("zipball_url").is_null ())
        r.zipball_url = json::value_to<string> (o.at ("zipball_url"));

      if (o.contains ("assets") && o.at ("assets").is_array ())
      {
        for (const auto& a : o.at ("assets").as_array ())
          r.assets.push_back (parse_asset (a));
      }
    }

    return r;
  }

  vector<github_api_traits::release_type> github_api_traits::
  parse_releases (const json::value& v)
  {
    vector<release_type> rs;

    if (v.is_array ())
    {
      for (const auto& r : v.as_array ())
        rs.push_back (parse_release (r));
    }

    return rs;
  }

  github_api::
  github_api (asio::io_context& c)
    : ioc_ (c)
  {
    traits_.user_agent = traits_type::user_agent ();
  }

  void github_api::
  set_proxy (string u)
  {
    traits_.proxy_url = move (u);

    // The client takes the proxy on construction, so recreate it.
    //
    client_.reset ();
  }

  void github_api::
  set_progress_callback (progress_callback_type cb)
  {
    progress_callback_ = move (cb);
  }

  http_client& github_api::
  ensure_client ()
  {
    if (!client_)
      client_.emplace (ioc_, traits_);

    return *client_;
  }

  void github_api::
  add_default_headers (http_request& req) const
  {
    if (!req.has_header ("User-Agent"))
      req.set_header ("User-Agent", traits_type::user_agent ());

    if (!req.has_header ("Accept"))
      req.set_header ("Accept", "application/vnd.github+json");

    if (!req.has_header ("X-GitHub-Api-Version"))
      req.set_header ("X-GitHub-Api-Version", traits_type::api_version ());
  }

  static http_method
  to_http_method (github_request::method_type m)
  {
    switch (m)
    {
      case github_request::method_type::get:     return http_method::get;
      case github_request::method_type::post:    return http_method::post;
      case github_request::method_type::put:     return http_method::put;
      case github_request::method_type::patch:   return http_method::patch;
      case github_request::method_type::delete_: return http_method::delete_;
    }

    return http_method::get;
  }

  github_api::response_type github_api::
  to_github_response (const http_response& r) const
  {
    response_type res;

    res.status_code = r.status_code ();
    res.body = r.body.value_or (string ());

    // Lower-case the header names so that we can look them up.
    //
    for (auto it (r.headers.begin ()); it != r.headers.end (); ++it)
    {
      string n (it->name);
      transform (n.begin (),
                 n.end (),
                 n.begin (),
                 [] (unsigned char c) { return tolower (c); });

      res.headers[move (n)] = it->value;
    }

    res.rate_limit = extract_rate_limit (res.headers);

    // On failure get the message from the JSON body or, if it is not JSON,
    // use the status code.
    //
    if (!res.success ())
    {
      try
      {
        json::value v (json::parse (res.body));
        if (v.is_object () && v.as_object ().contains ("message"))
          res.error_message =
            json::value_to<string> (v.as_object ().at ("message"));
      }
      catch (...)
      {
        res.error_message = "HTTP error: " + std::to_string (res.status_code);
      }
    }

    return res;
  }

  asio::awaitable<github_api::response_type> github_api::
  execute (request_type req)
  {
    // If the previous response exhausted the rate limit, then wait it out
    // instead of making a request that is bound to fail.
    //
    if (last_rate_limit_ && last_rate_limit_->is_exceeded ())
      co_await handle_rate_limit (*last_rate_limit_);

    // The endpoint is normally a full URL (see github_endpoint) but can also
    // be a path relative to the API base.
    //
    string u (req.url ());
    const string pre (endpoint_type::api_base);

    string full_url;
    if (u.find ("https://") == 0 || u.find ("http://") == 0)
      full_url = move (u);
    else
      full_url = pre + u;

    http_request hr (to_http_method (req.method), full_url);

    add_default_headers (hr);

    hr.normalize ();

    http_client& c (ensure_client ());

    response_type res;

    try
    {
      http_response raw (co_await c.request (hr));
      res = to_github_response (raw);

      if (res.rate_limit)
        last_rate_limit_ = *res.rate_limit;
    }
    catch (const exception& e)
    {
      res.status_code = 0;
      res.error_message = e.what ();
    }

    // If we are rate limited, wait it out and retry once.
    //
    // @@ A 403 for any other reason also ends up waiting.
    //
    if (res.is_rate_limited ())
    {
      if (res.rate_limit && res.rate_limit->is_exceeded ())
      {
        co_await handle_rate_limit (*res.rate_limit);
      }
      else
      {
        // For a secondary limit the headers don't show an exhausted limit,
        // so wait for the retry-after header seconds or a minute if there is
        // none.
        //
        github_rate_limit rl;
        rl.remaining = 0;

        uint64_t d (60);
        auto i (res.headers.find ("retry-after"));

        if (i != res.headers.end ())
        {
          try
          {
            d = stoull (i->second);
          }
          catch (...)
          {
          }
        }

        auto t (chrono::system_clock::now ());
        auto ts (static_cast<uint64_t> (
                   chrono::duration_cast<chrono::seconds> (
                     t.time_since_epoch ()).count ()));

        rl.reset = ts + d;

        co_await handle_rate_limit (rl);
      }

      try
      {
        http_response raw (co_await c.request (hr));
        res = to_github_response (raw);

        if (res.rate_limit)
          last_rate_limit_ = *res.rate_limit;
      }
      catch (const exception& e)
      {
        res.status_code = 0;
        res.error_message = e.what ();
      }
    }

    co_return res;
  }

  asio::awaitable<vector<github_api::release_type>>
  github_api::
  get_releases (string own,
                string rep,
                optional<uint32_t> pp)
  {
    request_type req (request_type::method_type::get,
                      endpoint_type::repo_releases (own, rep));

    if (pp)
      req.with_per_page (*pp);

    response_type res (co_await execute (move (req)));

    if (!res.success ())
      throw runtime_error (res.error_message.value_or ("Unable to get releases"));

    json::value v (json::parse (res.body));
    co_return traits_type::parse_releases (v);
  }

  asio::awaitable<github_api::release_type>
  github_api::
  get_latest_release (string own, string rep)
  {
    request_type req (request_type::method_type::get,
                      endpoint_type::repo_release_latest (own, rep));

    response_type res (co_await execute (move (req)));

    if (!res.success ())
      throw runtime_error (
        res.error_message.value_or ("Unable to get latest release"));

    json::value v (json::parse (res.body));
    co_return traits_type::parse_release (v);
  }

  optional<github_rate_limit> github_api::
  extract_rate_limit (const map<string, string>& hdrs)
  {
    github_rate_limit l;
    bool f (false);

    auto extract = [&hdrs] (const char* n, auto& fld)
    {
      auto i (hdrs.find (n));
      if (i != hdrs.end ())
      {
        try
        {
          if constexpr (is_same_v<decay_t<decltype (fld)>, uint64_t>)
            fld = stoull (i->second);
          else
            fld = stoul (i->second);

          return true;
        }
        catch (...) {}
      }
      return false;
    };

    if (extract ("x-ratelimit-limit", l.limit))         f = true;
    if (extract ("x-ratelimit-remaining", l.remaining)) f = true;
    if (extract ("x-ratelimit-reset", l.reset))         f = true;
    if (extract ("x-ratelimit-used", l.used))           f = true;

    return f ? optional<github_rate_limit> (l) : nullopt;
  }

  asio::awaitable<void> github_api::
  handle_rate_limit (github_rate_limit l)
  {
    // Wait an extra second in case our clock is ahead of the server's.
    //
    if (l.is_exceeded ())
    {
      auto w (l.seconds_until_reset () + 1);
      asio::steady_timer t (ioc_);

      if (progress_callback_)
      {
        progress_callback_ (
          "GitHub API rate limit exceeded. Waiting for reset...", w);

        for (auto r (w); r > 0; --r)
        {
          t.expires_after (chrono::seconds (1));
          co_await t.async_wait (asio::use_awaitable);

          progress_callback_ (
            "GitHub API rate limit exceeded. Waiting for reset...", r - 1);
        }
      }
      else
      {
        t.expires_after (chrono::seconds (w));
        co_await t.async_wait (asio::use_awaitable);
      }
    }
  }
}
