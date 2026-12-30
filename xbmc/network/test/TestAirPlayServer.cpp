/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include <string>

#include <gtest/gtest.h>
#include <plist/plist.h>

std::string getStringFromPlist(plist_t node);

TEST(TestAirPlayServer, OnlyAStringNodeHasAString)
{
  plist_t text = plist_new_string("http://example.com/video");
  EXPECT_EQ("http://example.com/video", getStringFromPlist(text));
  plist_free(text);

  plist_t number = plist_new_uint(1);
  EXPECT_EQ("", getStringFromPlist(number));
  plist_free(number);
}
