/*
 *  Copyright (C) 2026 Team Kodi
 *  This file is part of Kodi - https://kodi.tv
 *
 *  SPDX-License-Identifier: GPL-2.0-or-later
 *  See LICENSES/README.md for more information.
 */

#include "network/websocket/WebSocket.h"
#include "network/websocket/WebSocketV13.h"

#include <cstdint>
#include <memory>
#include <string>

#include <gtest/gtest.h>

namespace
{
constexpr char MASK[] = {0x11, 0x22, 0x33, 0x44};

std::string MaskedFrame(WebSocketFrameOpcode opcode, const std::string& payload, bool final)
{
  std::string frame;
  frame.push_back(static_cast<char>((final ? 0x80 : 0x00) | opcode));
  frame.push_back(static_cast<char>(0x80 | payload.size()));
  frame.append(MASK, sizeof(MASK));
  for (size_t i = 0; i < payload.size(); ++i)
    frame.push_back(static_cast<char>(payload[i] ^ MASK[i % 4]));
  return frame;
}

std::unique_ptr<CWebSocket> Connect()
{
  const std::string request = "GET /jsonrpc HTTP/1.1\r\n"
                              "Host: localhost\r\n"
                              "Upgrade: websocket\r\n"
                              "Connection: Upgrade\r\n"
                              "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
                              "Sec-WebSocket-Version: 13\r\n\r\n";
  std::string response;
  auto websocket = std::make_unique<CWebSocketV13>();
  EXPECT_TRUE(websocket->Handshake(request.data(), request.size(), response));
  EXPECT_EQ(WebSocketStateConnected, websocket->GetState());
  return websocket;
}
} // namespace

TEST(TestWebSocket, AMaskedFrameIsUnmasked)
{
  const std::string data = MaskedFrame(WebSocketTextFrame, "payload", true);

  const CWebSocketFrame frame(data.data(), data.size());
  ASSERT_TRUE(frame.IsValid());
  EXPECT_EQ(data.size(), frame.GetFrameLength());
  EXPECT_EQ("payload", std::string(frame.GetApplicationData(), frame.GetLength()));
}

TEST(TestWebSocket, AMaskedFrameMissingItsLastBytesIsInvalid)
{
  for (size_t missing = 1; missing <= sizeof(MASK); ++missing)
  {
    std::string data = MaskedFrame(WebSocketTextFrame, "payload", true);
    data.resize(data.size() - missing);

    const CWebSocketFrame frame(data.data(), data.size());
    EXPECT_FALSE(frame.IsValid()) << missing << " bytes missing";
  }
}

TEST(TestWebSocket, AFrameLengthThatOverflowsIsInvalid)
{
  std::string data("\x81\xFF", 2);
  data.append(8, '\xFF');
  data.append(MASK, sizeof(MASK));

  const CWebSocketFrame frame(data.data(), data.size());
  EXPECT_FALSE(frame.IsValid());
}

TEST(TestWebSocket, AFragmentOutlivesTheBufferItWasReadFrom)
{
  const auto websocket = Connect();
  bool send = false;

  std::string first = MaskedFrame(WebSocketTextFrame, "frag", false);
  const char* buffer = first.data();
  size_t length = first.size();
  EXPECT_EQ(nullptr, websocket->Handle(buffer, length, send));
  EXPECT_EQ(0u, length);
  first.assign(first.size(), '#');

  std::string second = MaskedFrame(WebSocketContinuationFrame, "mented", true);
  buffer = second.data();
  length = second.size();
  const std::unique_ptr<const CWebSocketMessage> message(websocket->Handle(buffer, length, send));
  ASSERT_NE(nullptr, message);
  ASSERT_TRUE(message->IsComplete());

  std::string payload;
  for (const CWebSocketFrame* frame : message->GetFrames())
    payload.append(frame->GetApplicationData(), frame->GetLength());
  EXPECT_EQ("fragmented", payload);
}
