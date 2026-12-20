// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/cache/cache-database.hxx>

#include <stdexcept>

#include <odb/query.hxx>
#include <odb/result.hxx>

#include <launcher/cache/cache-types-odb.hxx>

using namespace std;

namespace launcher
{
  cache_database::
  cache_database (const fs::path& d)
  {
    launcher::log::trace_l2 (categories::cache {},
                             "constructing cache_database");
    init (d);
  }

  cache_database::
  ~cache_database () {}

  void cache_database::
  init (const fs::path& d)
  {
    launcher::log::trace_l1 (categories::cache {},
                             "initializing cache database at root: {}",
                             d.string ());

    // Create the cache directory if it doesn't exist yet.
    //
    fs::path c (d / dir_name);

    if (!fs::exists (c))
    {
      launcher::log::trace_l2 (categories::cache {},
                               "cache directory {} does not exist, creating it",
                               c.string ());

      error_code e;
      fs::create_directories (c, e);

      if (e)
      {
        launcher::log::error (categories::cache {},
                              "failed to create cache directory: {}",
                              e.message ());
        throw runtime_error ("failed to create cache directory: " +
                             c.string () + ": " + e.message ());
      }
    }

    path_ = c / db_name;
    launcher::log::debug (categories::cache {},
                          "resolved database path to: {}",
                          path_.string ());

    // See if the database exists before opening it, which creates it, since
    // a new database needs its schema.
    //
    bool cr (!fs::exists (path_));
    if (cr)
      launcher::log::info (categories::cache {},
                           "database file missing, will bootstrap schema");

    launcher::log::trace_l2 (categories::cache {}, "opening sqlite database");
    db_ = make_unique<odb::sqlite::database> (path_.string (),
                                              SQLITE_OPEN_READWRITE |
                                                SQLITE_OPEN_CREATE);

    // Configure SQLite before anything else touches the database.
    //
    launcher::log::trace_l2 (categories::cache {}, "applying database pragmas");
    pragmas ();

    if (cr || auto_create)
    {
      launcher::log::trace_l2 (categories::cache {},
                               "checking/creating database schema");
      schema ();
    }
  }

  void cache_database::
  schema ()
  {
    // See if the tables exist. Note that create_schema() fails if they do
    // and ODB offers no way to ask, so we look in sqlite_master ourselves.
    //
    bool ex (false);
    {
      odb::transaction t (db_->begin ());

      odb::sqlite::connection& c (
        static_cast<odb::sqlite::connection&> (t.connection ()));

      sqlite3_stmt* s (nullptr);
      const char* q (
        "SELECT name FROM sqlite_master WHERE type='table' AND "
        "name='cached_files'");

      if (sqlite3_prepare_v2 (c.handle (), q, -1, &s, nullptr) == SQLITE_OK)
      {
        if (sqlite3_step (s) == SQLITE_ROW)
          ex = true;

        sqlite3_finalize (s);
      }
      else
        launcher::log::error (categories::cache {},
                              "sqlite3_prepare_v2 failed during schema check");

      t.commit ();
    }

    // Note that the transaction of the above check must be committed by now
    // since we can only have one active transaction per thread.
    //
    if (!ex)
    {
      launcher::log::info (categories::cache {},
                           "tables missing, telling ODB to create schema");

      odb::transaction t (db_->begin ());
      odb::schema_catalog::create_schema (*db_);
      t.commit ();
    }
    else
      launcher::log::trace_l3 (categories::cache {},
                               "database schema already exists");
  }

  void cache_database::
  pragmas ()
  {
    // Note that we use the SQLite handle directly since ODB's execute()
    // requires a transaction and some of these pragmas (journal_mode, for
    // example) cannot be changed inside one.
    //
    odb::connection_ptr c (db_->connection ());
    odb::sqlite::connection& sc (static_cast<odb::sqlite::connection&> (*c));
    sqlite3* h (sc.handle ());

    // Use the write-ahead log. Note that it only makes a difference for
    // concurrent access, which the exclusive locking below rules out for
    // now.
    //
    if (wal)
    {
      launcher::log::trace_l3 (categories::cache {}, "enabling WAL mode");
      sqlite3_exec (h, "PRAGMA journal_mode=WAL", nullptr, nullptr, nullptr);
    }

    // Trade durability for speed. The database is a cache, so if a crash
    // corrupts it, we can rebuild it by verifying the installed files.
    //
    launcher::log::trace_l3 (
      categories::cache {},
      "disabling synchronous mode and foreign keys, enabling exclusive locking "
      "and memory temp_store");

    sqlite3_exec (h, "PRAGMA synchronous=OFF", nullptr, nullptr, nullptr);
    sqlite3_exec (h, "PRAGMA foreign_keys=OFF", nullptr, nullptr, nullptr);
    sqlite3_exec (h,
                  "PRAGMA locking_mode=EXCLUSIVE",
                  nullptr,
                  nullptr,
                  nullptr);
    sqlite3_exec (h, "PRAGMA temp_store=MEMORY", nullptr, nullptr, nullptr);
  }

  void cache_database::
  store (const cached_file& f)
  {
    launcher::log::trace_l3 (categories::cache {},
                             "storing file in database: {}",
                             f.path ());

    odb::transaction t (db_->begin ());

    // Update the record if it exists and persist it otherwise. Note that
    // persist() throws if the record exists and we don't want to use the
    // exception for control flow.
    //
    // Note also that we replace the whole record, component included, since
    // the file may have moved to another component.
    //
    if (db_->find<cached_file> (f.path ()))
    {
      launcher::log::trace_l3 (categories::cache {},
                               "updating existing entry for: {}",
                               f.path ());
      db_->update (f);
    }
    else
    {
      launcher::log::trace_l3 (categories::cache {},
                               "persisting new entry for: {}",
                               f.path ());
      db_->persist (f);
    }

    t.commit ();
  }

  void cache_database::
  store (const vector<cached_file>& fs)
  {
    if (fs.empty ())
      return;

    launcher::log::trace_l2 (categories::cache {},
                             "batch storing {} files in database",
                             fs.size ());

    // Store all the records in a single transaction, which is a lot faster
    // than a transaction per record.
    //
    odb::transaction t (db_->begin ());

    for (const auto& f : fs)
    {
      // As above.
      //
      if (db_->find<cached_file> (f.path ()))
        db_->update (f);
      else
        db_->persist (f);
    }

    t.commit ();
    launcher::log::trace_l2 (categories::cache {}, "batch store complete");
  }

  void cache_database::
  erase (const string& p)
  {
    launcher::log::trace_l2 (categories::cache {},
                             "erasing file from database: {}",
                             p);

    odb::transaction t (db_->begin ());
    db_->erase<cached_file> (p);
    t.commit ();
  }

  void cache_database::
  erase (const vector<string>& ps)
  {
    if (ps.empty ())
      return;

    launcher::log::trace_l2 (categories::cache {},
                             "batch erasing {} files from database",
                             ps.size ());

    odb::transaction t (db_->begin ());

    for (const auto& p : ps)
      db_->erase<cached_file> (p);

    t.commit ();
  }

  vector<cached_file> cache_database::
  files (component_type c) const
  {
    launcher::log::trace_l2 (categories::cache {},
                             "querying all cached files for component {}",
                             static_cast<int> (c));

    using query = odb::query<cached_file>;
    vector<cached_file> r;

    odb::transaction t (db_->begin ());
    odb::result<cached_file> rs (
      db_->query<cached_file> (query::component == c));

    for (auto& f : rs)
      r.push_back (f);

    t.commit ();

    launcher::log::trace_l3 (categories::cache {},
                             "query returned {} files",
                             r.size ());
    return r;
  }

  optional<component_version> cache_database::
  version (component_type c) const
  {
    launcher::log::trace_l3 (categories::cache {},
                             "querying version for component {}",
                             static_cast<int> (c));

    odb::transaction t (db_->begin ());
    shared_ptr<component_version> v (db_->find<component_version> (c));
    t.commit ();

    if (v)
      launcher::log::trace_l3 (categories::cache {},
                               "component version found: {}",
                               v->tag ());
    else
      launcher::log::trace_l3 (categories::cache {},
                               "component version not found");

    return v ? optional<component_version> (*v) : nullopt;
  }

  void cache_database::
  version (component_type c, const string& v)
  {
    launcher::log::info (categories::cache {},
                         "updating version for component {} to {}",
                         static_cast<int> (c),
                         v);

    // Update the version if it exists and persist it otherwise (as in
    // store()).
    //
    odb::transaction t (db_->begin ());

    shared_ptr<component_version> e (db_->find<component_version> (c));

    if (e)
    {
      e->set_tag (v);
      e->set_installed_at (current_timestamp ());
      db_->update (*e);
    }
    else
    {
      component_version cv (c, v, current_timestamp ());
      db_->persist (cv);
    }

    t.commit ();
  }

  optional<user_setting> cache_database::
  setting (const string& k) const
  {
    launcher::log::trace_l3 (categories::cache {},
                             "querying user setting: {}",
                             k);

    odb::transaction t (db_->begin ());
    shared_ptr<user_setting> s (db_->find<user_setting> (k));
    t.commit ();

    if (s)
      launcher::log::trace_l3 (categories::cache {},
                               "user setting found: {} = {}",
                               k,
                               s->val ());
    else
      launcher::log::trace_l3 (categories::cache {},
                               "user setting not found: {}",
                               k);

    return s ? optional<user_setting> (*s) : nullopt;
  }

  string cache_database::
  setting_value (const string& k) const
  {
    launcher::log::trace_l3 (categories::cache {},
                             "querying user setting value directly: {}",
                             k);

    auto s (setting (k));
    return s ? s->val () : string ();
  }

  void cache_database::
  setting (const string& k, const string& v)
  {
    launcher::log::info (categories::cache {},
                         "writing user setting: {} = {}",
                         k,
                         v);

    // As above.
    //
    odb::transaction t (db_->begin ());

    shared_ptr<user_setting> e (db_->find<user_setting> (k));

    if (e)
    {
      launcher::log::trace_l3 (categories::cache {},
                               "updating existing user setting: {}",
                               k);
      e->val (v);
      db_->update (*e);
    }
    else
    {
      launcher::log::trace_l3 (categories::cache {},
                               "persisting new user setting: {}",
                               k);
      user_setting s (k, v);
      db_->persist (s);
    }

    t.commit ();
  }
}
