// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/download/download-task.hxx>

using namespace std;

namespace launcher
{
  download_task::download_task (download_request r)
    : request (move (r))
  {
  }

  void
  download_task::set_state (download_state s)
  {
    state.store (s);
  }

  void
  download_task::update_progress (uint64_t d, uint64_t t)
  {
    // A total of 0 means that the server didn't send the content length, so
    // keep the one that we know, if any.
    //
    progress.downloaded_bytes = d;

    if (t > 0)
      progress.total_bytes = t;

    if (on_progress)
      on_progress (progress);
  }

  bool
  download_task::completed () const
  {
    return state.load () == download_state::completed;
  }

  bool
  download_task::failed () const
  {
    return state.load () == download_state::failed;
  }
}
