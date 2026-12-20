// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <quill/Logger.h>
#include <quill/LogMacros.h>

namespace launcher
{
  // The diagnostics are written by the quill backend thread to the console
  // and to cache/launcher.log. The file gets every record of the logger's
  // level (Info, TraceL3 in the development build) and above, while the
  // console only gets warnings and errors since it shares the terminal with
  // the progress screen. For example:
  //
  // LOG_INFO (logger (), "updating {}", name);
  //
  // Note that the records are queued and written asynchronously, with the
  // queue drained when the process exits normally.

  // Start the backend and create the logger, with the file in cache/ of the
  // current directory. Should be called once, before anything else uses the
  // logger from another thread.
  //
  void
  start_logging ();

  // Return the diagnostics logger. Until start_logging() is called, which
  // the tests don't do, it discards the records.
  //
  quill::Logger*
  logger ();
}
