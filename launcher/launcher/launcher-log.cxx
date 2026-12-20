// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/launcher-log.hxx>

#include <chrono>

#include <quill/Backend.h>
#include <quill/Frontend.h>
#include <quill/sinks/ConsoleSink.h>
#include <quill/sinks/FileSink.h>
#include <quill/sinks/NullSink.h>

using namespace std;
using namespace quill;

namespace launcher
{
  namespace
  {
    Logger* logger_ (nullptr);
  }

  void
  start_logging ()
  {
    Backend::start ({
      .enable_yield_when_idle               = true,
      .sleep_duration                       = 0ns,
      .wait_for_queues_to_empty_before_exit = true,
      .check_printable_char                 = {},
      .log_level_short_codes                =
      {
        "3", "2", "1", "D", "I", "N", "W", "E", "C", "B", "_"
      }
    });

    ConsoleSinkConfig c;
    c.set_colour_mode (ConsoleSinkConfig::ColourMode::Always);

    FileSinkConfig r;
    r.set_filename_append_option (FilenameAppendOption::StartDateTime);

    auto cs (Frontend::create_or_get_sink<ConsoleSink> ("cs", c));
    auto fs (Frontend::create_or_get_sink<FileSink> ("cache/launcher.log", r));

    cs->set_log_level_filter (LogLevel::Warning);

    PatternFormatterOptions pf (
      "%(time) [%(log_level_short_code)] %(message)",
      "%H:%M:%S.%Qms",
      Timezone::LocalTime);

    Logger* l (Frontend::create_or_get_logger ("launcher",
                                               {cs, fs},
                                               pf,
                                               ClockSource::system ()));

    // In the development build we get the whole trace.
    //
#if LAUNCHER_DEVELOP
    l->set_log_level (LogLevel::TraceL3);
#else
    l->set_log_level (LogLevel::Info);
#endif

    logger_ = l;
  }

  Logger*
  logger ()
  {
    if (logger_ != nullptr)
      return logger_;

    static Logger* const r ([] ()
    {
      Logger* l (
        Frontend::create_or_get_logger (
          "null",
          Frontend::create_or_get_sink<NullSink> ("null")));

      l->set_log_level (LogLevel::None);
      return l;
    } ());

    return r;
  }
}
