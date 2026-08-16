// --------------------------------------------------------------------------
// |              _    _ _______     .----.      _____         _____        |
// |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
// |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
// |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
// |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
// |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
// |                              . _ _  .                                  |
// --------------------------------------------------------------------------
//
// All Rights Reserved.
// Any use of this source code is subject to a license agreement with the
// AUTOSAR development cooperation.
// More information is available at www.autosar.org.
//
// Disclaimer
//
// This work (specification and/or software implementation) and the material
// contained in it, as released by AUTOSAR, is for the purpose of information
// only. AUTOSAR and the companies that have contributed to it shall not be
// liable for any use of the work.
//
// The material contained in this work is protected by copyright and other
// types of intellectual property rights. The commercial exploitation of the
// material contained in this work requires a license to such intellectual
// property rights.
//
// This work may be utilized or reproduced without any modification, in any
// form or by any means, for informational purposes only. For any other
// purpose, no part of the work may be utilized or reproduced, in any form
// or by any means, without permission in writing from the publisher.
//
// The work has been developed for automotive applications only. It has
// neither been developed, nor tested for non-automotive applications.
//
// The word AUTOSAR and the AUTOSAR logo are registered trademarks.
// --------------------------------------------------------------------------

#include "wrsomeip/someipMessage.h"
#include "gtest/gtest.h"
#include <cstring>

namespace
{
constexpr SERVICE service{0x231};
constexpr INSTANCE instance{0xf62};
constexpr METHOD method{0x71};
constexpr CLIENT client{0x445};
constexpr SESSION session{0xb4};
constexpr PROTOCOL_VERSION protVer{0x7};
constexpr INTERFACE_VERSION ifaceVer{0x3};
constexpr auto SIZE = 4U;
std::array<std::uint8_t, SIZE> buf{0xa2, 0x45, 0xdc, 0x92};
}  // namespace

TEST(MessageTest, newHeaderShouldBeZeroInitialized)
{
    const auto header = someipHeaderNew();
    ASSERT_TRUE(header);

    char zeroHeadeBuf[sizeof(SOMEIP_HEADER)] = {};
    EXPECT_TRUE(std::memcmp(header, zeroHeadeBuf, sizeof(SOMEIP_HEADER)) == 0);
    someipHeaderDelete(header);
}

TEST(MessageTest, newMessageShouldBeZeroInitialized)
{
    const auto msg = someipMessageNew();
    ASSERT_TRUE(msg);

    char zeroMsgBuf[sizeof(SOMEIP_MESSAGE)] = {};
    EXPECT_TRUE(std::memcmp(msg, zeroMsgBuf, sizeof(SOMEIP_MESSAGE)) == 0);

    someipMessageDelete(msg, NOT_RCV_MSG);
}

TEST(MessageTest, msgShouldBeInitializedWithoutPayload)
{
    auto msg = someipMessageNew();
    ASSERT_EQ(OK, someipMessageInit(msg));

    const auto header = msg->pHdr;
    ASSERT_TRUE(header);
    EXPECT_TRUE(msg->pSer);
    EXPECT_EQ(msg, header->pItsMsg);
    EXPECT_EQ(SOMEIP_PROTOCOL_VERSION, header->protVer);
    EXPECT_EQ(SOMEIP_INTERFACE_VERSION, header->ifaceVer);

    EXPECT_FALSE(msg->pData);
    EXPECT_EQ(0, msg->sz);

    someipMessageDelete(msg, NOT_RCV_MSG);
}

TEST(MessageTest, requestMsgShouldBeInitialized)
{
    constexpr auto reliable = TRUE;
    const auto req = someipCreateRequest(reliable);
    ASSERT_TRUE(req);

    const auto header = req->pHdr;
    ASSERT_TRUE(header);
    ASSERT_TRUE(req->pData);

    EXPECT_EQ(E_REQUEST, header->msgType);
    EXPECT_EQ(E_OK, header->retCode);
    EXPECT_EQ(SOMEIP_PROTOCOL_VERSION, header->protVer);
    EXPECT_EQ(SOMEIP_INTERFACE_VERSION, header->ifaceVer);
    EXPECT_EQ(SOMEIP_HEADER_SIZE, header->length);

    EXPECT_EQ(SOMEIP_SD_MAX_TCP_PAYLOAD, req->sz);
    EXPECT_EQ(reliable, req->reliable);

    someipMessageDelete(req, NOT_RCV_MSG);
}

TEST(MessageTest, responseMsgShouldBeInitializedFromRequestMsg)
{
    constexpr auto reliable = FALSE;
    constexpr auto isLoc = TRUE;

    auto req = someipCreateRequest(reliable);
    ASSERT_TRUE(req);

    req->pHdr->service = service;
    req->pHdr->instance = instance;
    req->pHdr->method = method;
    req->pHdr->client = client;
    req->pHdr->session = session;
    req->pHdr->protVer = protVer;
    req->pHdr->ifaceVer = ifaceVer;
    req->isLoc = isLoc;

    const auto resp = someipCreateResponse(req);
    const auto header = resp->pHdr;
    ASSERT_TRUE(header);
    ASSERT_TRUE(req->pData);

    EXPECT_EQ(E_RESPONSE, header->msgType);
    EXPECT_EQ(E_OK, header->retCode);

    EXPECT_EQ(service, header->service);
    EXPECT_EQ(instance, header->instance);
    EXPECT_EQ(method, header->method);
    EXPECT_EQ(client, header->client);
    EXPECT_EQ(session, header->session);
    EXPECT_EQ(protVer, header->protVer);
    EXPECT_EQ(ifaceVer, header->ifaceVer);
    EXPECT_EQ(reliable, resp->reliable);
    EXPECT_EQ(isLoc, resp->isLoc);

    someipMessageDelete(req, NOT_RCV_MSG);
    someipMessageDelete(resp, NOT_RCV_MSG);
}

TEST(MessageTest, notifyMsgShouldBeInitialized)
{
    constexpr auto reliable = TRUE;
    const auto notifyMsg = someipCreateNotifMsg(reliable);
    ASSERT_TRUE(notifyMsg);

    const auto header = notifyMsg->pHdr;
    ASSERT_TRUE(header);
    ASSERT_TRUE(notifyMsg->pData);

    EXPECT_EQ(E_NOTIFICATION, header->msgType);
    EXPECT_EQ(E_OK, header->retCode);
    EXPECT_EQ(SOMEIP_PROTOCOL_VERSION, header->protVer);
    EXPECT_EQ(SOMEIP_INTERFACE_VERSION, header->ifaceVer);
    EXPECT_EQ(SOMEIP_HEADER_SIZE, header->length);

    EXPECT_EQ(SOMEIP_SD_MAX_TCP_PAYLOAD, notifyMsg->sz);
    EXPECT_EQ(reliable, notifyMsg->reliable);

    someipMessageDelete(notifyMsg, NOT_RCV_MSG);
}

TEST(MessageTest, recvMsgShouldBeInitialized)
{

    const auto recvMsg = someipCreateRecvMsg(buf.data(), buf.size());
    ASSERT_TRUE(recvMsg);

    const auto header = recvMsg->pHdr;
    ASSERT_TRUE(header);
    EXPECT_TRUE(recvMsg->pSer);
    EXPECT_EQ(recvMsg, header->pItsMsg);
    EXPECT_EQ(SOMEIP_PROTOCOL_VERSION, header->protVer);
    EXPECT_EQ(SOMEIP_INTERFACE_VERSION, header->ifaceVer);

    EXPECT_EQ(buf.data(), recvMsg->pData);
    EXPECT_EQ(buf.size(), recvMsg->sz);

    someipMessageDelete(recvMsg, RCV_MSG);
}

TEST(MessageTest, shouldSerializeAndDeserializeHeader)
{
    auto msg = someipCreateRequest(TRUE);
    auto header = msg->pHdr;

    constexpr uint32_t length = 0x3c35a1;
    header->service = service;
    header->instance = instance;
    header->method = method;
    header->length = length;
    header->client = client;
    header->session = session;
    header->protVer = protVer;
    header->ifaceVer = ifaceVer;

    ASSERT_TRUE(someipMessageHeaderSerial(msg));

    auto destMsg = someipMessageNew();
    someipMessageInit(destMsg);

    free(destMsg->pSer);
    destMsg->pSer = msg->pSer;
    destMsg->pSer->pos = 0;

    ASSERT_TRUE(someipMessageHeaderDeserial(destMsg));
    const auto destHeader = destMsg->pHdr;

    EXPECT_EQ(service, destHeader->service);
    EXPECT_EQ(method, destHeader->method);
    EXPECT_EQ(length, destHeader->length);
    EXPECT_EQ(client, destHeader->client);
    EXPECT_EQ(session, destHeader->session);
    EXPECT_EQ(protVer, destHeader->protVer);
    EXPECT_EQ(ifaceVer, destHeader->ifaceVer);
    EXPECT_EQ(header->msgType, destHeader->msgType);
    EXPECT_EQ(OK, destHeader->retCode);

    EXPECT_EQ(0, destHeader->instance);

    destMsg->pSer = nullptr;
    someipMessageDelete(msg, NOT_RCV_MSG);
    someipMessageDelete(destMsg, NOT_RCV_MSG);
}

TEST(MessageTest, msgTpShouldBeInitialized)
{
    constexpr auto reliable = TRUE;

    auto req = someipCreateRequest(reliable);
    ASSERT_TRUE(req);

    req->pHdr->service = service;
    req->pHdr->instance = instance;
    req->pHdr->method = method;
    req->pHdr->client = client;
    req->pHdr->session = session;
    req->pHdr->protVer = protVer;
    req->pHdr->ifaceVer = ifaceVer;

    req->pPld = someipPayloadNew(buf.data(), SIZE);

    SOMEIP_MESSAGE_TP* msgTp = someipMsgTpTxCreate(req);
    ASSERT_TRUE(msgTp);

    EXPECT_TRUE(std::equal(msgTp->pPld->pData, msgTp->pPld->pData + msgTp->pldSize, buf.data()));
    EXPECT_EQ(SIZE, msgTp->pPld->size);
    EXPECT_EQ(SIZE, msgTp->pldSize);

    ASSERT_TRUE(msgTp->pMsgSeg);
    EXPECT_EQ(SOMEIP_SD_MAX_TCP_PAYLOAD, msgTp->pMsgSeg->sz);
    EXPECT_EQ(reliable, msgTp->pMsgSeg->reliable);

    EXPECT_EQ(protVer, msgTp->pMsgSeg->pHdr->protVer);
    EXPECT_EQ(ifaceVer, msgTp->pMsgSeg->pHdr->ifaceVer);
    EXPECT_EQ(SOMEIP_HEADER_SIZE, msgTp->pMsgSeg->pHdr->length);

    EXPECT_EQ(service, msgTp->pMsgSeg->pHdr->service);
    EXPECT_EQ(method, msgTp->pMsgSeg->pHdr->method);
    EXPECT_EQ(client, msgTp->pMsgSeg->pHdr->client);
    EXPECT_EQ(session, msgTp->pMsgSeg->pHdr->session);
    EXPECT_EQ(SOMEIP_HEADER_SIZE, msgTp->pMsgSeg->pHdr->length);

    EXPECT_EQ(E_REQUEST | SOMEIP_TP_MESSAGE_TYPE, msgTp->pMsgSeg->pHdr->msgType);
    EXPECT_FALSE(msgTp->pTmr);

    someipMessageDelete(req, NOT_RCV_MSG);
    someipMsgTpDelete(msgTp);
}
