// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <boost/asio.hpp>

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include <launcher/launcher-progress.hxx>
#include <launcher/progress/progress.hxx>
#include <launcher/update/update.hxx>

namespace launcher
{
  namespace asio = boost::asio;
  namespace fs = std::filesystem;

  // Update of the launcher itself from its GitHub releases.
  //
  class update_coordinator
  {
  public:
    using discovery_type = update_discovery;
    using installer_type = update_installer;
    using version_type = launcher_version;
    using info_type = update_info;

    explicit
    update_coordinator (asio::io_context& ioc);

    update_coordinator (const update_coordinator&) = delete;
    update_coordinator& operator= (const update_coordinator&) = delete;

    // Configuration.
    //

    // Set the version of the running launcher, which a release has to be
    // newer than to be an update.
    //
    void
    set_current_version (const version_type& version);

    void
    set_include_prerelease (bool include);

    // Set the coordinator that shows the progress of the download.
    //
    void
    set_progress_coordinator (progress_coordinator* progress);

    // Updating.
    //

    // Check for a release that is newer than the running launcher and
    // return the outcome. The update that the check finds is available as
    // last_update_info().
    //
    asio::awaitable<update_status>
    check_for_updates ();

    // Download the update and put it in place of the running launcher.
    //
    asio::awaitable<update_result>
    install_update (info_type info);

    // Restart into the installed update, or into the running executable if
    // there is none, passing it the arguments (see
    // update_installer::schedule_restart()).
    //
    bool
    restart (const std::vector<std::string>& args);

    const info_type&
    last_update_info () const noexcept;

    discovery_type&
    discovery () noexcept;

  private:
    discovery_type discovery_;
    installer_type installer_;

    std::string owner_ = "iw4x";
    std::string repo_ = "launcher";
    version_type current_version_;
    info_type last_update_info_;
    progress_coordinator* progress_coord_ = nullptr;
    fs::path last_installed_path_;
  };

  // Create the update coordinator with the version of this launcher.
  //
  std::unique_ptr<update_coordinator>
  make_update_coordinator (asio::io_context& ioc);
}
