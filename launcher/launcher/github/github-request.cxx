// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/github/github-request.hxx>

#include <sstream>

using namespace std;

namespace launcher
{
  github_request::
  github_request (method_type m, string e)
    : method (m), endpoint (move (e))
  {
  }

  github_request& github_request::
  with_query (string k, string v)
  {
    query_params[move (k)] = move (v);
    return *this;
  }

  github_request& github_request::
  with_per_page (uint32_t n)
  {
    return with_query ("per_page", to_string (n));
  }

  string github_request::
  url () const
  {
    ostringstream os;
    os << endpoint;

    if (!query_params.empty ())
    {
      bool f (true); // First parameter.

      for (const auto& [k, v] : query_params)
      {
        os << (f ? '?' : '&');
        os << k << '=' << v;
        f = false;
      }
    }

    return os.str ();
  }
}
