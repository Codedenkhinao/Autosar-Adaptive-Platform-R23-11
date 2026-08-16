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

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include "ara/tsync/ptp/message_type.h"
#include "ara/tsync/ptp/sync_message.h"
#include "ara/tsync/ptp/follow_up_message.h"

namespace ara
{
namespace tsync
{
namespace ptp
{
/// @brief SYNC Message Tests
class SyncMessageTestSuite : public ::testing::Test
{
public:
    SyncMessage* syncMsg_;
    void SetUp() override
    {
        syncMsg_ = new SyncMessage(0, true, 0);
    }

    void TearDown() override
    {
        delete syncMsg_;
    }
};

TEST_F(SyncMessageTestSuite, SetgetTransportSpecific)
{
    syncMsg_->SetTransportSpecific();
    EXPECT_EQ(syncMsg_->GetTransportSpecific(), 1);
}

TEST_F(SyncMessageTestSuite, SetgetMessageType)
{
    syncMsg_->SetMessageType(MessageType::kSync);
    EXPECT_EQ(syncMsg_->GetMessageType(), MessageType::kSync);
}

TEST_F(SyncMessageTestSuite, SetgetVersionPTP)
{
    syncMsg_->SetVersionPTP();
    EXPECT_EQ(syncMsg_->GetVersionPTP(), 2);
}

TEST_F(SyncMessageTestSuite, SetgetMessageLength)
{
    syncMsg_->SetMessageLength(44);
    EXPECT_EQ(syncMsg_->GetMessageLength(), 44);
}

TEST_F(SyncMessageTestSuite, SetgetFlags)
{
    std::vector<std::uint8_t> flags = {2, 8};
    syncMsg_->SetFlags(2, 8);
    EXPECT_EQ(syncMsg_->GetFlags(), flags);
}

TEST_F(SyncMessageTestSuite, SetgetCorrectionField)
{
    ara::tsync::ptp::CorrectionField cField;
    cField.tNs_ = std::chrono::nanoseconds(12345678);
    syncMsg_->SetCorrectionField(cField);
    EXPECT_EQ(syncMsg_->GetCorrectionField().tNs_, std::chrono::nanoseconds(12345678));
}

TEST_F(SyncMessageTestSuite, SetgetClockIdentity)
{
    std::uint64_t srcMac{0xE4E70242A125};
    std::uint64_t srcMacEui64{0xE4E702FFFE42A125};
    syncMsg_->SetClockIdentity(reinterpret_cast<const std::uint8_t*>(&srcMac));
    EXPECT_EQ(syncMsg_->GetClockIdentity(), srcMacEui64);
}

TEST_F(SyncMessageTestSuite, SetgetSourcePortNumber)
{
    syncMsg_->SetSourcePortNumber(1);
    EXPECT_EQ(syncMsg_->GetSourcePortNumber(), 1);
}

TEST_F(SyncMessageTestSuite, SetgetSequenceNumber)
{
    syncMsg_->SetSequenceNumber(100);
    EXPECT_EQ(syncMsg_->GetSequenceNumber(), 100);
}

TEST_F(SyncMessageTestSuite, SetgetControlField)
{
    syncMsg_->SetControlField(0);
    EXPECT_EQ(syncMsg_->GetControlField(), 0);
}

TEST_F(SyncMessageTestSuite, SetgetLogMessageInterval)
{
    syncMsg_->SetLogMessageInterval(0.125f);
    EXPECT_EQ(syncMsg_->GetLogMessageInterval(), 0.125f);
}

/** @brief Follow_Up Message Tests */
class FollowUpMessageTestSuite : public ::testing::Test
{
public:
    FollowUpMessage* followUpMsg_;
    void SetUp() override
    {
        followUpMsg_ = new FollowUpMessage(0, true, 0);
    }

    void TearDown() override
    {
        delete followUpMsg_;
    }
};

TEST_F(FollowUpMessageTestSuite, SetgetPreciseOriginTimestamp)
{
    std::chrono::nanoseconds tNs = std::chrono::nanoseconds(4024768577346);
    followUpMsg_->SetPreciseOriginTimestamp(tNs);
    EXPECT_EQ(followUpMsg_->GetPreciseOriginTimestamp(), tNs);
}

TEST_F(FollowUpMessageTestSuite, SetgetTLV)
{
    IeeeTlv tlv;
    tlv.tlvType = TLVType::kOrganizationExtension;
    tlv.lengthField = 1;
    tlv.organizationId = 2;
    tlv.organizationSubType = 3;
    tlv.cumulativeScaledRateOffset = 4;
    tlv.gmTimeBaseIndicator = 5;
    std::array<std::uint8_t, 12> lastGMPhaseChange = {0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xA, 0xB, 0xC};
    tlv.lastGMPhaseChange = lastGMPhaseChange;
    tlv.scaledLastGmFreqChange = 6;
    followUpMsg_->SetTLV(tlv);

    IeeeTlv rxTlv = followUpMsg_->GetTLV();
    EXPECT_EQ(rxTlv.tlvType, TLVType::kOrganizationExtension);
    EXPECT_EQ(rxTlv.lengthField, 1);
    EXPECT_EQ(rxTlv.organizationId, 2);
    EXPECT_EQ(rxTlv.organizationSubType, 3);
    EXPECT_EQ(rxTlv.cumulativeScaledRateOffset, 4);
    EXPECT_EQ(rxTlv.gmTimeBaseIndicator, 5);
    EXPECT_EQ(rxTlv.scaledLastGmFreqChange, 6);
    for (std::uint8_t i = 0; i < lastGMPhaseChange.size(); i++) {
        EXPECT_EQ(rxTlv.lastGMPhaseChange[i], lastGMPhaseChange[i]);
    }
}

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
