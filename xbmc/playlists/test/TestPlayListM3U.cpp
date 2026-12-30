/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "FileItem.h"
#include "filesystem/SpecialProtocol.h"
#include "playlists/PlayListM3U.h"
#include "utils/URIUtils.h"

#include <cstdio>
#include <fstream>
#include <memory>
#include <string>

#include <gtest/gtest.h>

using namespace KODI;

TEST(TestPlayListM3U, ASavedPlayListStartsWithTheStandardHeader)
{
  const std::string path{
      URIUtils::AddFileToFolder(CSpecialProtocol::TranslatePath("special://temp/"), "saved.m3u")};

  PLAYLIST::CPlayListM3U saved;
  saved.Add(std::make_shared<CFileItem>("http://example.com/stream", false));
  saved.Save(path);

  std::string header;
  {
    std::ifstream file(path);
    std::getline(file, header);
  }
  EXPECT_EQ(header, "#EXTM3U");

  PLAYLIST::CPlayListM3U loaded;
  EXPECT_TRUE(loaded.Load(path));
  std::remove(path.c_str());

  ASSERT_EQ(loaded.size(), 1);
  EXPECT_EQ(loaded[0]->GetPath(), "http://example.com/stream");
}
