// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <chrono>
#include <string>
#include <vector>
#include <cstdlib>      // exit()
#include <fstream>
#include <iterator>
#include <utility>      // pair
#include <iostream>
#include <optional>
#include <algorithm>    // ranges::find(), ranges::sort()
#include <exception>
#include <filesystem>

#include <launcher/manifest/manifest.hxx>
#include <launcher/cache/cache-types.hxx>
#include <launcher/cache/cache-database.hxx>
#include <launcher/cache/cache-reconciler.hxx>

using namespace std;
using namespace launcher;

namespace
{
  [[noreturn]] void
  fail (const string& m)
  {
    cerr << "error: " << m << endl;
    exit (1);
  }

  const pair<const char*, component_type> components[] =
  {
    {"client",     component_type::client},
    {"rawfiles",   component_type::rawfiles},
    {"dlc",        component_type::dlc},
    {"helper",     component_type::helper},
    {"launcher",   component_type::launcher},
    {"client-x64", component_type::client_x64},
    {"assets-x64", component_type::assets_x64}
  };

  component_type
  to_component (const string& s)
  {
    auto i (ranges::find (components, s, [] (const auto& c)
    {
      return string (c.first);
    }));

    if (i == ranges::end (components))
      fail ("invalid component '" + s + "'");

    return i->second;
  }

  const char*
  to_text (reconcile_action a)
  {
    switch (a)
    {
    case reconcile_action::none:     return "none";
    case reconcile_action::download: return "download";
    case reconcile_action::verify:   return "verify";
    case reconcile_action::remove:   return "remove";
    }

    return "";
  }

  const char*
  to_text (file_state s)
  {
    switch (s)
    {
    case file_state::valid:   return "valid";
    case file_state::stale:   return "stale";
    case file_state::missing: return "missing";
    }

    return "";
  }

  // Read the update manifest from the file and link its files to their
  // archives.
  //
  manifest
  load (const string& f)
  {
    ifstream is (f);

    if (!is)
      fail ("unable to read '" + f + "'");

    manifest m (string ((istreambuf_iterator<char> (is)),
                        istreambuf_iterator<char> ()));
    m.link_files ();
    return m;
  }
}

// Usage: argv[0] <command> [<argument>...]
//
// Run the command with the reconciler of the installation in the current
// working directory and print its result to stdout, with the paths relative
// to the installation.
//
// plan <manifest> <component> <version>
//    Plan the update of the component to the version of the manifest file
//    and print the items:
//
//    download <path> <size> <hash>
//
// track <component> <version> <path>...
//    Record the files as installed for the component version.
//
// files <component>
//    Print the recorded files of the component, sorted by path:
//
//    <path> <version> <size> <hash>
//
// audit <component>
//    Print the state of each recorded file of the component, sorted by
//    path:
//
//    <path> <state>
//
// clean <manifest> <component>
//    Forget the recorded files of the component that the manifest file no
//    longer lists and print them, sorted.
//
// stamp <component> <tag>
//    Record the component as installed at the tag.
//
// outdated <component> <tag>
//    Print whether the component is outdated compared to the tag.
//
// set-mtime <path>
//    Set the modification time of the file to 2000-01-01.
//
// An absent hash prints as '-'.
//
int
main (int argc, char* argv[])
{
  vector<string> as (argv + 1, argv + argc);
  const string c (!as.empty () ? as[0] : "");
  const size_t n (as.size ());

  try
  {
    const filesystem::path root (filesystem::current_path ());

    if (c == "set-mtime" && n == 2)
    {
      // Pick a time that every platform can represent. Wine, for example,
      // stops at 2106.
      //
      // Note that libc++ doesn't support clock_cast() for file_clock while
      // MSVC's file_clock doesn't have from_sys(). Note also that with
      // libstdc++ 13 the conversion only compiles from seconds.
      //
      using namespace chrono;

      sys_seconds t (sys_days (year (2000) / January / 1));

#ifdef _LIBCPP_VERSION
      filesystem::last_write_time (as[1], file_clock::from_sys (t));
#else
      filesystem::last_write_time (as[1], clock_cast<file_clock> (t));
#endif
      return 0;
    }

    cache_database db (root);
    reconciler r (db, root);

    auto rel = [&root] (const filesystem::path& p)
    {
      return p.lexically_relative (root).generic_string ();
    };

    auto hash = [] (const string& h) {return h.empty () ? "-" : h;};

    if (c == "plan" && n == 4)
    {
      manifest m (load (as[1]));
      vector<reconcile_item> is (r.plan (m, to_component (as[2]), as[3]));

      for (const reconcile_item& i: is)
        cout << to_text (i.action)
             << ' ' << rel (i.path)
             << ' ' << i.expected_size
             << ' ' << hash (i.expected_hash) << endl;
    }
    else if (c == "track" && n >= 4)
    {
      vector<filesystem::path> ps;

      for (size_t i (3); i != n; ++i)
        ps.push_back (root / as[i]);

      if (ps.size () == 1)
        r.track (ps[0], to_component (as[1]), as[2]);
      else
        r.track (ps, to_component (as[1]), as[2]);
    }
    else if (c == "files" && n == 2)
    {
      vector<cached_file> fs (db.files (to_component (as[1])));
      ranges::sort (fs, {}, &cached_file::path);

      for (const cached_file& f: fs)
        cout << rel (f.path ())
             << ' ' << f.version ()
             << ' ' << f.size ()
             << ' ' << hash (f.hash ()) << endl;
    }
    else if (c == "audit" && n == 2)
    {
      vector<pair<cached_file, file_state>> fs (
        r.audit (to_component (as[1])));

      ranges::sort (fs, {}, [] (const auto& p) {return p.first.path ();});

      for (const auto& [f, st]: fs)
        cout << rel (f.path ()) << ' ' << to_text (st) << endl;
    }
    else if (c == "clean" && n == 3)
    {
      vector<string> os (r.clean (load (as[1]),
                                  to_component (as[2])));
      ranges::sort (os);

      for (const string& o: os)
        cout << rel (o) << endl;
    }
    else if (c == "stamp" && n == 3)
      r.stamp (to_component (as[1]), as[2]);
    else if (c == "outdated" && n == 3)
      cout << boolalpha << r.outdated (to_component (as[1]), as[2]) << endl;
    else
      fail ("invalid arguments\n"
            "  info: usage: driver <command> [<argument>...]");
  }
  catch (const exception& e)
  {
    fail (e.what ());
  }
}
