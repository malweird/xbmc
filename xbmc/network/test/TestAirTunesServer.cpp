/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include <map>
#include <string>

#include <gtest/gtest.h>

std::map<std::string, std::string> decodeDMAP(const char* buffer, unsigned int size);

namespace
{
const std::string LISTING_HEADER("mlit\0\0\0\0", 8);
}

TEST(TestAirTunesServer, MetadataIsDecoded)
{
  const std::string data = LISTING_HEADER + std::string("minm\0\0\0\x05Title", 13) +
                           std::string("asar\0\0\0\x04Name", 12);

  const auto metadata = decodeDMAP(data.data(), data.size());
  ASSERT_EQ(2u, metadata.size());
  EXPECT_EQ("Title", metadata.at("minm"));
  EXPECT_EQ("Name", metadata.at("asar"));
}

TEST(TestAirTunesServer, MetadataBeyondTheBufferIsIgnored)
{
  const std::string valid = LISTING_HEADER + std::string("minm\0\0\0\x05Title", 13);

  for (const std::string& truncated :
       {std::string("as"), std::string("asar\0\0", 6), std::string("asar\0\0\0\x05Name", 12),
        std::string("asar\xFF\xFF\xFF\xFFName", 12)})
  {
    const std::string data = valid + truncated;
    const auto metadata = decodeDMAP(data.data(), data.size());
    ASSERT_EQ(1u, metadata.size());
    EXPECT_EQ("Title", metadata.at("minm"));
  }
}
