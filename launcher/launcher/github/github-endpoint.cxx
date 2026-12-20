// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/github/github-endpoint.hxx>

#include <sstream>

using namespace std;

namespace launcher
{
  namespace
  {
    // Return the API base URL followed by the arguments.
    //
    template <typename... A>
    string
    build_endpoint (A&&... a)
    {
      ostringstream os;
      os << github_endpoint::api_base;
      (os << ... << a);
      return os.str ();
    }
  }

  string github_endpoint::
  repo_releases (const string& o, const string& r)
  {
    return build_endpoint ("/repos/", o, "/", r, "/releases");
  }

  string github_endpoint::
  repo_release_latest (const string& o, const string& r)
  {
    return build_endpoint ("/repos/", o, "/", r, "/releases/latest");
  }
}
