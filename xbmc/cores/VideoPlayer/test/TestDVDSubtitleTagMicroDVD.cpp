/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "cores/VideoPlayer/DVDSubtitles/DVDSubtitleTagMicroDVD.h"

#include <string>

#include <gtest/gtest.h>

namespace
{
std::string Convert(std::string line)
{
  CDVDSubtitleTagMicroDVD tags;
  tags.ConvertLine(line);
  return line;
}
} // namespace

TEST(TestDVDSubtitleTagMicroDVD, AnUppercaseStyleAppliesToAllLines)
{
  EXPECT_EQ("{\\b1}one\ntwo{\\b0}", Convert("{Y:b}one|two"));
  EXPECT_EQ("{\\i1}one\ntwo{\\i0}", Convert("{Y:i}one|two"));
  EXPECT_EQ("{\\u1}one\ntwo{\\u0}", Convert("{Y:u}one|two"));
  EXPECT_EQ("{\\s1}one\ntwo{\\s0}", Convert("{Y:s}one|two"));
}

TEST(TestDVDSubtitleTagMicroDVD, ALowercaseStyleAppliesToItsLine)
{
  EXPECT_EQ("{\\u1}one{\\u0}\ntwo", Convert("{y:u}one|two"));
  EXPECT_EQ("{\\s1}one{\\s0}\ntwo", Convert("{y:s}one|two"));
}
