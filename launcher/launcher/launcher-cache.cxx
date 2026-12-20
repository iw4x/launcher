// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-cache.hxx>

#include <algorithm>    // ranges::all_of()

using namespace std;

namespace launcher
{
  cache_coordinator::
  cache_coordinator (const fs::path& d)
    : db_ (d),
      rec_ (db_, d)
  {
  }

  bool cache_coordinator::
  outdated (component_type c, const string& t) const
  {
    return rec_.outdated (c, t);
  }

  optional<string> cache_coordinator::
  version (component_type c) const
  {
    return rec_.version (c);
  }

  vector<pair<cached_file, file_state>> cache_coordinator::
  audit (component_type c) const
  {
    return rec_.audit (c);
  }

  bool cache_coordinator::
  installed (component_type c) const
  {
    if (!version (c))
      return false;

    auto fs (audit (c));

    return !fs.empty () && ranges::all_of (fs, [] (const auto& p)
    {
      return p.second == file_state::valid;
    });
  }

  vector<reconcile_item> cache_coordinator::
  plan (const manifest& m,
        component_type c,
        const string& v)
  {
    return rec_.plan (m, c, v);
  }

  void cache_coordinator::
  track (const fs::path& p,
         component_type c,
         const string& v,
         const string& h)
  {
    rec_.track (p, c, v, h);
  }

  void cache_coordinator::
  track (const vector<fs::path>& ps,
         component_type c,
         const string& v)
  {
    rec_.track (ps, c, v);
  }

  void cache_coordinator::
  stamp (component_type c, const string& t)
  {
    rec_.stamp (c, t);
  }

  void cache_coordinator::
  forget (const fs::path& p)
  {
    rec_.forget (p);
  }

  vector<string> cache_coordinator::
  clean (const manifest& m, component_type c)
  {
    return rec_.clean (m, c);
  }

  cache_coordinator::database_type& cache_coordinator::
  database () noexcept
  {
    return db_;
  }
}
