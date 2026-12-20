// Copyright (c) the IW4x authors (see the AUTHORS file).
// SPDX-License-Identifier: GPL-3.0-or-later

#include <launcher/manifest/manifest.hxx>

#include <boost/json/parse.hpp>
#include <boost/json/value_to.hpp>

#include <stdexcept>
#include <algorithm>

namespace launcher
{
  manifest::
  manifest (const std::string& json_str, manifest_format k)
    : kind (k)
  {
    try
    {
      json::value jv (json::parse (json_str));

      if (!jv.is_object ())
        throw std::invalid_argument ("manifest JSON must be an object");

      const json::object& obj (jv.as_object ());

      switch (kind)
      {
        case manifest_format::update:
          parse_update (obj);
          break;
        case manifest_format::dlc:
          parse_dlc (obj);
          break;
      }
    }
    catch (const std::exception& e)
    {
      throw std::runtime_error (std::string ("failed to parse manifest: ") + e.what ());
    }
  }

  void manifest::
  link_files ()
  {
    for (auto& file : files)
    {
      if (file.archive_name)
      {
        for (auto& archive : archives)
        {
          if (archive.name == *file.archive_name)
          {
            archive.files.push_back (file);
            break;
          }
        }
      }
    }
  }

  void manifest::
  parse_update (const json::object& obj)
  {
    // Parse the archives.
    //
    if (obj.contains ("archives") && obj.at ("archives").is_array ())
    {
      for (const auto& ja : obj.at ("archives").as_array ())
      {
        if (!ja.is_object ())
          continue;

        const auto& ao (ja.as_object ());

        manifest_archive archive;

        if (ao.contains ("blake3") && ao.at ("blake3").is_string ())
          archive.hash = launcher::hash (json::value_to<std::string> (ao.at ("blake3")));

        if (ao.contains ("size"))
        {
          if (ao.at ("size").is_int64 ())
            archive.size = ao.at ("size").as_int64 ();
          else if (ao.at ("size").is_uint64 ())
            archive.size = ao.at ("size").as_uint64 ();
        }

        if (ao.contains ("name") && ao.at ("name").is_string ())
          archive.name = json::value_to<std::string> (ao.at ("name"));

        if (ao.contains ("url") && ao.at ("url").is_string ())
          archive.url = json::value_to<std::string> (ao.at ("url"));

        if (!archive.empty ())
          archives.push_back (std::move (archive));
      }
    }

    // Parse the files.
    //
    if (obj.contains ("files") && obj.at ("files").is_array ())
    {
      for (const auto& jf : obj.at ("files").as_array ())
      {
        if (!jf.is_object ())
          continue;

        const auto& fo (jf.as_object ());

        manifest_file file;

        if (fo.contains ("blake3") && fo.at ("blake3").is_string ())
          file.hash = launcher::hash (json::value_to<std::string> (fo.at ("blake3")));

        if (fo.contains ("size"))
        {
          if (fo.at ("size").is_int64 ())
            file.size = fo.at ("size").as_int64 ();
          else if (fo.at ("size").is_uint64 ())
            file.size = fo.at ("size").as_uint64 ();
        }

        if (fo.contains ("path") && fo.at ("path").is_string ())
          file.path = json::value_to<std::string> (fo.at ("path"));

        if (fo.contains ("asset_name") && fo.at ("asset_name").is_string ())
          file.asset_name = json::value_to<std::string> (fo.at ("asset_name"));

        if (fo.contains ("archive") && fo.at ("archive").is_string ())
          file.archive_name = json::value_to<std::string> (fo.at ("archive"));

        if (!file.empty ())
          files.push_back (std::move (file));
      }
    }
  }

  void manifest::
  parse_dlc (const json::object& obj)
  {
    // As above but without the archive.
    //
    if (obj.contains ("files") && obj.at ("files").is_array ())
    {
      for (const auto& jf : obj.at ("files").as_array ())
      {
        if (!jf.is_object ())
          continue;

        const auto& fo (jf.as_object ());

        manifest_file file;

        if (fo.contains ("blake3") && fo.at ("blake3").is_string ())
          file.hash = launcher::hash (json::value_to<std::string> (fo.at ("blake3")));

        if (fo.contains ("size"))
        {
          if (fo.at ("size").is_int64 ())
            file.size = fo.at ("size").as_int64 ();
          else if (fo.at ("size").is_uint64 ())
            file.size = fo.at ("size").as_uint64 ();
        }

        if (fo.contains ("path") && fo.at ("path").is_string ())
          file.path = json::value_to<std::string> (fo.at ("path"));

        if (fo.contains ("asset_name") && fo.at ("asset_name").is_string ())
          file.asset_name = json::value_to<std::string> (fo.at ("asset_name"));

        if (!file.empty ())
          files.push_back (std::move (file));
      }
    }
  }
}
