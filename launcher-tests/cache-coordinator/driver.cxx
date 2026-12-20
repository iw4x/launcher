// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <string>
#include <vector>
#include <cstdlib>      // exit()
#include <iostream>
#include <exception>
#include <filesystem>

#include <launcher/launcher-cache.hxx>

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
}

// Run the command on the rawfiles component of the installation in the
// current directory.
//
// track <name>...
//    Record the named files, which must exist, along with the component at
//    version 1.0.0.
//
// installed
//    Print whether the component is installed.
//
int
main (int argc, char* argv[])
try
{
  if (argc < 2)
    fail ("command expected");

  const string c (argv[1]);

  filesystem::path d (filesystem::current_path ());
  cache_coordinator cc (d);

  if (c == "installed")
  {
    if (argc != 2)
      fail ("unexpected argument");

    cout << (cc.installed (component_type::rawfiles) ? "true" : "false")
         << '\n';
    return 0;
  }

  if (c != "track")
    fail ("unknown command '" + c + "'");

  if (argc < 3)
    fail ("file name expected");

  vector<filesystem::path> fs;

  for (int i (2); i != argc; ++i)
    fs.push_back (d / argv[i]);

  cc.track (fs, component_type::rawfiles, "1.0.0");
  cc.stamp (component_type::rawfiles, "1.0.0");
}
catch (const exception& e)
{
  fail (e.what ());
}
