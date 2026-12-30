/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "network/EventClient.h"
#include "network/EventPacket.h"

#include <cstdint>
#include <memory>
#include <string>

#include <gtest/gtest.h>

using namespace EVENTCLIENT;
using namespace EVENTPACKET;

namespace
{
void AppendBE(std::string& data, uint32_t value, int bytes)
{
  for (int shift = (bytes - 1) * 8; shift >= 0; shift -= 8)
    data.push_back(static_cast<char>((value >> shift) & 0xFF));
}

std::unique_ptr<CEventPacket> Packet(uint32_t sequence, uint32_t total, const std::string& payload)
{
  std::string data("XBMC\x02\x00", 6);
  AppendBE(data, PT_ACTION, 2);
  AppendBE(data, sequence, 4);
  AppendBE(data, total, 4);
  AppendBE(data, static_cast<uint32_t>(payload.size()), 2);
  AppendBE(data, 1, 4);
  data.append(10, '\0');
  data.append(payload);

  auto packet = std::make_unique<CEventPacket>(static_cast<int>(data.size()), data.data());
  EXPECT_TRUE(packet->IsValid());
  return packet;
}

// An action split over two packets: the action type, then its null terminated name
const std::string FIRST_PART{"\x01"
                             "Noop(",
                             6};
const std::string SECOND_PART{")\0", 2};

void ExpectActionIsReceived(CEventClient& client)
{
  client.ProcessEvents();
  CEventAction action;
  ASSERT_TRUE(client.GetNextAction(action));
  EXPECT_EQ("Noop()", action.actionName);
}
} // namespace

TEST(TestEventClient, ASplitMessageIsReassembled)
{
  CEventClient client;
  EXPECT_TRUE(client.AddPacket(Packet(2, 2, SECOND_PART)));
  EXPECT_TRUE(client.AddPacket(Packet(1, 2, FIRST_PART)));
  ExpectActionIsReceived(client);
}

TEST(TestEventClient, ASequenceNumberOutsideTheMessageIsRejected)
{
  CEventClient client;
  EXPECT_FALSE(client.AddPacket(Packet(0, 2, FIRST_PART)));
  EXPECT_FALSE(client.AddPacket(Packet(3, 2, FIRST_PART)));

  EXPECT_TRUE(client.AddPacket(Packet(1, 2, FIRST_PART)));
  EXPECT_TRUE(client.AddPacket(Packet(2, 2, SECOND_PART)));
  ExpectActionIsReceived(client);
}

TEST(TestEventClient, PacketsOfDifferentMessagesAreNotCombined)
{
  CEventClient client;
  EXPECT_TRUE(client.AddPacket(Packet(3, 3, FIRST_PART)));

  EXPECT_TRUE(client.AddPacket(Packet(2, 2, SECOND_PART)));
  EXPECT_TRUE(client.AddPacket(Packet(1, 2, FIRST_PART)));
  ExpectActionIsReceived(client);
}
