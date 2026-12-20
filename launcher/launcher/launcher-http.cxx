// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-http.hxx>

#include <sstream>
#include <stdexcept>

#include <launcher/http/http-client.hxx>

using namespace std;

namespace launcher
{
  // Describe the error response for an exception message.
  //
  static string
  fmt_err (const http_response& r)
  {
    ostringstream o;
    o << "HTTP " << r.status_code () << " " << r.reason;

    // Include the start of the body, which explains the error, and leave
    // out the rest, which can be a whole HTML page.
    //
    if (r.body && !r.body->empty ())
    {
      const string& b (*r.body);
      const size_t m (200);

      if (b.size () <= m)
        o << ": " << b;
      else
        o << ": " << b.substr (0, m) << "...";
    }

    return o.str ();
  }

  http_coordinator::http_coordinator (asio::io_context& i)
    : client_ (i) {}

  http_coordinator::http_coordinator (asio::io_context& i,
                                      const http_client_traits& t)
    : client_ (i, t) {}

  asio::awaitable<string> http_coordinator::
  get (string u)
  {
    response_type r (co_await client_.get (u));

    if (r.is_error ())
      throw runtime_error (fmt_err (r));

    if (!r.body)
      co_return string ();

    co_return *r.body;
  }
}
