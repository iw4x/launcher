// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <launcher/cache/cache.hxx>

#include <launcher/manifest/manifest.hxx>

namespace launcher
{
  namespace fs = std::filesystem;

  // Installation files of the components, brought up to date with their
  // release manifests through the reconciler.
  //
  class cache_coordinator
  {
  public:
    using database_type = cache_database;
    using reconciler_type = reconciler;

    // Open the cache database of the installation directory, creating it if
    // it doesn't exist.
    //
    explicit
    cache_coordinator (const fs::path& dir);

    cache_coordinator (const cache_coordinator&) = delete;
    cache_coordinator& operator= (const cache_coordinator&) = delete;

    // Versions.
    //

    // Return true if the recorded version of the component is not the tag
    // (see reconciler::outdated()). Note that this doesn't look at the files.
    //
    bool
    outdated (component_type c, const std::string& tag) const;

    // Return the recorded version of the component, if any.
    //
    std::optional<std::string>
    version (component_type c) const;

    // Inspection.
    //

    // Return the state of every recorded file of the component.
    //
    std::vector<std::pair<cached_file, file_state>>
    audit (component_type c) const;

    // Return true if the component is installed, that is, it is recorded at
    // a version and all its recorded files, of which there is at least one,
    // match their records. This is what we can find out about the component
    // without its release.
    //
    bool
    installed (component_type c) const;

    // Planning.
    //

    // Return the plan that brings the component up to date with the
    // manifest at the version (see reconciler::plan()).
    //
    std::vector<reconcile_item>
    plan (const manifest& m,
          component_type c,
          const std::string& v);

    // Recording (see the reconciler functions of the same names).
    //

    void
    track (const fs::path& p,
           component_type c,
           const std::string& v,
           const std::string& h = "");

    void
    track (const std::vector<fs::path>& ps,
           component_type c,
           const std::string& v);

    void
    stamp (component_type c, const std::string& tag);

    void
    forget (const fs::path& p);

    // Return the records of the component's files that are no longer in the
    // manifest (see reconciler::clean()). Note that the files themselves are
    // left alone.
    //
    std::vector<std::string>
    clean (const manifest& m, component_type c);

    // Database maintenance.
    //

    database_type&
    database () noexcept;

  private:
    database_type db_;
    reconciler_type rec_;
  };
}
