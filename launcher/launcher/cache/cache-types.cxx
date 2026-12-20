// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/cache/cache-types.hxx>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

#include <blake3.h>

using namespace std;

namespace launcher
{
  std::int64_t
  get_file_mtime (const fs::path& p)
  {
    auto t (fs::last_write_time (p));
    return t.time_since_epoch ().count ();
  }

  std::int64_t
  current_timestamp ()
  {
    auto t (chrono::system_clock::now ());
    auto e (t.time_since_epoch ());

    return chrono::duration_cast<chrono::seconds> (e).count ();
  }

  string
  compute_blake3 (const fs::path& p)
  {
    ifstream i (p, ios::binary);
    if (!i)
      return string ();

    blake3_hasher h;
    blake3_hasher_init (&h);

    // Hash the file in 1MB chunks.
    //
    constexpr size_t n (1048576);
    vector<char> b (n);

    while (i)
    {
      i.read (b.data (), n);

      // Note that the last read (as well as a failed one) can come up short,
      // so we hash as many bytes as gcount() reports.
      //
      size_t c (static_cast<size_t> (i.gcount ()));
      if (c != 0)
        blake3_hasher_update (&h, b.data (), c);
    }

    uint8_t d[BLAKE3_OUT_LEN];
    blake3_hasher_finalize (&h, d, BLAKE3_OUT_LEN);

    // Format the digest as lower-case hex digits.
    //
    ostringstream o;
    o << hex << setfill ('0');

    for (int j (0); j < BLAKE3_OUT_LEN; ++j)
      o << setw (2) << static_cast<int> (d[j]);

    return o.str ();
  }

  blake3_hash::
  blake3_hash (std::string hex)
  {
    hex.erase (remove_if (hex.begin (),
                          hex.end (),
                          [] (unsigned char c) { return isspace (c); }),
               hex.end ());

    if (hex.empty ())
      return; // No digest.

    if (hex.size () != 64)
      throw invalid_argument (
        "invalid blake3 hash length (" + to_string (hex.size ()) +
        " chars, expected 64): " + hex);

    // Validate the digits and normalize them to lower case.
    //
    for (char& c : hex)
    {
      auto u (static_cast<unsigned char> (c));

      if (!isxdigit (u))
        throw invalid_argument (
          "invalid blake3 hash character: " + std::string (1, c));

      c = static_cast<char> (tolower (u));
    }

    hex_ = move (hex);
  }

  blake3_hash blake3_hash::
  of_file (const fs::path& p)
  {
    std::string h (compute_blake3 (p));

    if (h.empty ())
      return blake3_hash ();

    return blake3_hash (move (h));
  }
}
