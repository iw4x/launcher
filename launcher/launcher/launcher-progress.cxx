// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-progress.hxx>

#include <cmath>
#include <iomanip>
#include <sstream>

#include <launcher/progress/progress-manager.hxx>
#include <launcher/progress/progress-tracker.hxx>

using namespace std;

namespace launcher
{
  progress_coordinator::
  progress_coordinator (asio::io_context& c)
    : manager_ (c)
  {
  }

  void progress_coordinator::
  start ()
  {
    manager_.start ();
  }

  asio::awaitable<void> progress_coordinator::
  stop ()
  {
    co_await manager_.stop ();
  }

  bool progress_coordinator::
  running () const noexcept
  {
    return manager_.running ();
  }

  shared_ptr<progress_coordinator::entry_type> progress_coordinator::
  add_entry (string l)
  {
    return manager_.add_entry (move (l));
  }

  void progress_coordinator::
  remove_entry (shared_ptr<entry_type> e)
  {
    manager_.remove_entry (move (e));
  }

  void progress_coordinator::
  update_progress (shared_ptr<entry_type> e, uint64_t c, uint64_t t)
  {
    // The metrics only feed the display, which can show a slightly stale
    // value, so we use the relaxed memory order throughout.
    //
    auto& m (e->metrics ());
    m.current_bytes.store (c, memory_order_relaxed);
    m.total_bytes.store (t, memory_order_relaxed);

    // An entry without a total is never complete.
    //
    progress_state s ((t > 0 && c >= t)
                      ? progress_state::completed
                      : progress_state::active);

    m.state.store (s, memory_order_relaxed);

    auto& tr (e->tracker ());
    tr.update (c);

    m.speed.store (tr.speed (), memory_order_relaxed);
  }

  void progress_coordinator::
  show_dialog (string t, string m)
  {
    manager_.show_dialog (move (t), move (m));
  }

  void progress_coordinator::
  hide_dialog ()
  {
    manager_.hide_dialog ();
  }
}
