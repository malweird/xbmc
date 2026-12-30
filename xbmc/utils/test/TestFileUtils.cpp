/*
 *  Copyright (C) 2005-2018 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "FileItem.h"
#include "ServiceBroker.h"
#include "URL.h"
#include "filesystem/File.h"
#include "settings/MediaSourceSettings.h"
#include "settings/Settings.h"
#include "settings/SettingsComponent.h"
#include "test/TestUtils.h"
#include "utils/FileUtils.h"
#include "utils/URIUtils.h"

#include <gtest/gtest.h>

TEST(TestFileUtils, DeleteItem_CFileItemPtr)
{
  XFILE::CFile *tmpfile;
  std::string tmpfilepath;

  ASSERT_NE(nullptr, (tmpfile = XBMC_CREATETEMPFILE("")));
  tmpfilepath = XBMC_TEMPFILEPATH(tmpfile);

  CFileItemPtr item(new CFileItem(tmpfilepath, tmpfilepath));
  item->SetFolder(false);
  item->Select(true);
  tmpfile->Close();  //Close tmpfile before we try to delete it
  EXPECT_TRUE(CFileUtils::DeleteItem(item));
  EXPECT_FALSE(XBMC_DELETETEMPFILE(tmpfile));
}

TEST(TestFileUtils, DeleteItemString)
{
  XFILE::CFile *tmpfile;

  ASSERT_NE(nullptr, (tmpfile = XBMC_CREATETEMPFILE("")));
  tmpfile->Close();  //Close tmpfile before we try to delete it
  EXPECT_TRUE(CFileUtils::DeleteItem(XBMC_TEMPFILEPATH(tmpfile)));
  EXPECT_FALSE(XBMC_DELETETEMPFILE(tmpfile));
}

//! \brief An empty playlists path names no folder, so it shares nothing for remote access
TEST(TestFileUtils, AnEmptyPlaylistsPathSharesNothing)
{
  const auto settings = CServiceBroker::GetSettingsComponent()->GetSettings();
  const std::string before = settings->GetString(CSettings::SETTING_SYSTEM_PLAYLISTSPATH);

  settings->SetString(CSettings::SETTING_SYSTEM_PLAYLISTSPATH, "");
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("special://temp/remote-access.txt"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("music/remote-access.m3u"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("mixed/remote-access.m3u"));

  settings->SetString(CSettings::SETTING_SYSTEM_PLAYLISTSPATH, "special://temp/playlists/");
  EXPECT_TRUE(CFileUtils::RemoteAccessAllowed("special://temp/playlists/remote-access.m3u"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("special://temp/remote-access.txt"));

  settings->SetString(CSettings::SETTING_SYSTEM_PLAYLISTSPATH, before);
}

//! \brief An always-allowed root is allowed with or without its trailing slash
TEST(TestFileUtils, RemoteAccessAllowsARootWithOrWithoutItsSlash)
{
  for (const char* path :
       {"library://video", "library://video/", "library://video/movies/titles/",
        "library://video_flat", "library://music", "library://music/", "addons://sources",
        "addons://sources/video/", "sources://video", "sources://video/", "sources://video/movies",
        "special://skin", "upnp://", "plugin://plugin.video.x", "virtualpath://upnproot",
        "virtualpath://upnproot/"})
  {
    EXPECT_TRUE(CFileUtils::RemoteAccessAllowed(path)) << path;
  }
}

//! \brief A stack or multipath is only allowed when all of its parts are
TEST(TestFileUtils, RemoteAccessChecksEveryPartOfAPath)
{
  auto& sources = CMediaSourceSettings::GetInstance().GetSources(KODI::MEDIA::MediaSection::VIDEO);
  const std::vector<CMediaSource> before = sources;
  CMediaSource source;
  source.strName = "Shared";
  source.strPath = "/shared/";
  sources = {source};

  EXPECT_TRUE(CFileUtils::RemoteAccessAllowed("multipath://%2fshared%2fa%2f/%2fshared%2fb%2f/"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("multipath://%2fshared%2f/%2fprivate%2f/"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("multipath://%2fshared%2f..%2fprivate%2f/"));

  EXPECT_TRUE(CFileUtils::RemoteAccessAllowed("stack:///shared/a.avi , /shared/b.avi"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("stack:///shared/a.avi , /private/b.avi"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("stack:///shared/../private/a.avi"));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("stack:///private/a.avi , /../../../shared/b.avi"));

  const auto inZip = [](const std::string& path, const std::string& file)
  { return "zip://" + CURL::Encode(path) + "/" + file; };
  const std::string mixed{"multipath://%2fshared%2f/%2fprivate%2f/"};
  EXPECT_TRUE(CFileUtils::RemoteAccessAllowed(inZip("/shared/a.zip", "a.avi")));
  EXPECT_TRUE(CFileUtils::RemoteAccessAllowed("stack://" + inZip("/shared/a.zip", "a.avi") + " , " +
                                              inZip("/shared/b.zip", "b.avi")));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed(inZip(mixed, "a.avi")));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed(
      inZip("stack:///private/a.zip , /../../../shared/b.zip", "a.avi")));

  // Stacks and multipaths do not nest
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed("stack://stack:///shared/a.avi"));
  EXPECT_FALSE(
      CFileUtils::RemoteAccessAllowed("stack://" + inZip("stack:///shared/a.zip", "a.avi")));

  // The root of an archive, with a source of more than one path
  source.strPath = "multipath://%2fshared%2fa%2f/%2fshared%2fb%2f/";
  source.vecPaths = {"/shared/a/", "/shared/b/"};
  sources = {source};
  EXPECT_TRUE(CFileUtils::RemoteAccessAllowed(source.strPath));
  EXPECT_FALSE(CFileUtils::RemoteAccessAllowed(inZip(source.strPath + "%2fprivate%2f/", "")));

  sources = before;
}

/* Executing RenameFile() requires input from the user */
// static bool RenameFile(const std::string &strFile);

TEST(TestFileUtils, GetModificationDateOfDiscImagePlaylist)
{
  // A playlist within a disc image, alone or as the first part of a stack, has the image's date
  const std::string image{XBMC_REF_FILE_PATH(
      "xbmc/video/test/testdata/moviestack_blurayiso/Movie_(2001)/Movie_(2001)_part1.iso")};
  const std::string playlist{URIUtils::GetBlurayPlaylistPath(image, 1003)};
  const std::string otherPlaylist{URIUtils::GetBlurayPlaylistPath(
      XBMC_REF_FILE_PATH(
          "xbmc/video/test/testdata/moviestack_blurayiso/Movie_(2001)/Movie_(2001)_part2.iso"),
      1003)};
  ASSERT_TRUE(URIUtils::IsBlurayPath(playlist));

  const CDateTime imageDate{CFileUtils::GetModificationDate(0, image)};
  ASSERT_TRUE(imageDate.IsValid());
  EXPECT_EQ(CFileUtils::GetModificationDate(0, playlist), imageDate);
  EXPECT_EQ(CFileUtils::GetModificationDate(0, "stack://" + playlist + " , " + otherPlaylist),
            imageDate);
}
