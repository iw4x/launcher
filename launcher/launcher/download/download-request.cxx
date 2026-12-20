// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/download/download-request.hxx>

using namespace std;

namespace launcher
{
  bool download_request::
  valid () const
  {
    bool r (!urls.empty () && !target.empty ());
    return r;
  }
}
