/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "filesystem/SpecialProtocol.h"
#include "network/cddb.h"
#include "utils/URIUtils.h"

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

using namespace CDDB;

namespace
{
class CTestCDDB : public Xcddb
{
public:
  using Xcddb::addInexactList;
};
} // namespace

TEST(TestCDDB, InexactMatchesAreListed)
{
  CTestCDDB cddb;
  cddb.addInexactList("211 Found inexact matches, list follows (until terminating `.')\r\n"
                      "rock c90cf90f Modern Talking / Album: Victory\r\n"
                      "misc de0d020f Ready for the victory\r\n"
                      ".\r\n");

  EXPECT_EQ("Modern Talking", cddb.getInexactArtist(1));
  EXPECT_EQ("Album: Victory", cddb.getInexactTitle(1));
  EXPECT_EQ("", cddb.getInexactArtist(2));
  EXPECT_EQ("Ready for the victory", cddb.getInexactTitle(2));
}

TEST(TestCDDB, InexactMatchFieldsCanBeOfAnyLength)
{
  const std::string genre(500, 'g');
  const std::string discid(500, 'd');
  const std::string artist(5000, 'a');
  const std::string title(5000, 't');

  CTestCDDB cddb;
  cddb.addInexactList(
      ("211 Found\r\n" + genre + " " + discid + " " + artist + " / " + title + "\r\n.\r\n")
          .c_str());

  EXPECT_EQ(artist, cddb.getInexactArtist(1));
  EXPECT_EQ(title, cddb.getInexactTitle(1));
}

TEST(TestCDDB, ACachedEntryLargerThanOneReadIsParsed)
{
  const std::string cache = CSpecialProtocol::TranslatePath("special://temp/");
  constexpr uint32_t discid = 0xc90cf90f;

  std::string entry = "210 rock c90cf90f\r\nDTITLE=Artist / Album\r\n";
  for (int track = 0; track < 99; ++track)
    entry += "TTITLE" + std::to_string(track) + "=" + std::string(60, 'x') + "\r\n";
  entry += "TTITLE99=Last\r\n.\r\n";
  ASSERT_GT(entry.size(), 4096u);

  CTestCDDB cddb;
  cddb.setCacheDir(cache);
  ASSERT_TRUE(cddb.writeCacheFile(entry.c_str(), discid));
  EXPECT_TRUE(cddb.queryCache(discid));
  EXPECT_EQ("Last", cddb.getTrackTitle(100));
}
