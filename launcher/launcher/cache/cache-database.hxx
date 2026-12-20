// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <launcher/cache/cache-types.hxx>

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <odb/database.hxx>
#include <odb/transaction.hxx>
#include <odb/schema-catalog.hxx>
#include <odb/sqlite/database.hxx>

#include <launcher/launcher-log.hxx>

namespace launcher
{
  namespace fs = std::filesystem;

  // Launcher cache: the SQLite database with the records of the installed
  // files, the installed component versions, and the settings.
  //
  class cache_database
  {
  public:
    // Database file name and the directory, relative to the installation
    // root, that contains it.
    //
    static constexpr const char* db_name = "iw4x.db";
    static constexpr const char* dir_name = "cache";

    // Schema version. Note that we don't migrate the schema since the cache
    // is wiped whenever the launcher version changes (see
    // installation::reset_cache()).
    //
    static constexpr unsigned int schema_ver = 1;

    // Whether to create the schema of an existing database if its tables are
    // missing. The schema of a new database is always created.
    //
    static constexpr bool auto_create = true;

    // Whether to use the write-ahead log instead of the rollback journal.
    //
    static constexpr bool wal = true;

    // Open the cache database of the installation root, creating the cache
    // directory, the database, and its schema if they don't exist yet. Throw
    // std::runtime_error if the cache directory cannot be created and
    // odb::exception if the database cannot be opened.
    //
    explicit
    cache_database (const fs::path& root);

    cache_database (const cache_database&) = delete;
    cache_database& operator= (const cache_database&) = delete;

    ~cache_database ();

  public:
    // File records. A file is identified by its normalized absolute path
    // (see reconciler::key()).
    //

    // Store the record, replacing the existing record of the same file, if
    // any. The second version stores all the records in a single
    // transaction.
    //
    void
    store (const cached_file& f);

    void
    store (const std::vector<cached_file>& fs);

    // Erase the record of the file or the records of the files,
    // respectively.
    //
    void
    erase (const std::string& p);

    void
    erase (const std::vector<std::string>& ps);

    // Return the records of the component.
    //
    std::vector<cached_file>
    files (component_type c) const;

  public:
    // Component versions.
    //

    // Return the installed version of the component or nullopt if it is not
    // installed.
    //
    std::optional<component_version>
    version (component_type c) const;

    // Record the tag as the installed version of the component, installed
    // now.
    //
    void
    version (component_type c, const std::string& tag);

  public:
    // Settings.
    //

    // Return the setting or nullopt if it is not set.
    //
    std::optional<user_setting>
    setting (const std::string& key) const;

    // Return the value of the setting or the empty string if it is not set.
    //
    std::string
    setting_value (const std::string& key) const;

    // Set the value of the setting, adding the setting if necessary.
    //
    void
    setting (const std::string& key, const std::string& value);

  private:
    void
    init (const fs::path& root);

    // Create the schema unless its tables already exist.
    //
    void
    schema ();

    // Configure SQLite for our use of the database (see the implementation
    // for details).
    //
    void
    pragmas ();

    fs::path path_;
    std::unique_ptr<odb::sqlite::database> db_;
  };
}
