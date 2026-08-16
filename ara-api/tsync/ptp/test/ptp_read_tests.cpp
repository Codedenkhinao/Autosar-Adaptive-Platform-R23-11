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

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "ara/tsync/ptp/ptp_config.h"
#include "ara/tsync/ptp/ptp.h"
#include "ara/tsync/ptp/message.h"
#include "ara/tsync/ptp/sync_message.h"
#include "ara/tsync/ptp/follow_up_message.h"
#include "ara/tsync/ptp/utils.h"
#include "raw_socket_mock.h"
#include "clock_mock.h"
#include <chrono>

using ::testing::Return;
using ::testing::_;
using ::testing::InSequence;

static constexpr std::uint8_t kPtpMessageMaxLength = 90;  // bytes
static constexpr std::uint8_t kEthernetHeaderLength = 14;

namespace ara
{
namespace tsync
{
namespace ptp
{

class PtpReadTestSuite : public ::testing::Test
{
public:
    RawSocketMock rawSocketMock{};
    ClockMock clockMock{};
    class PtpReadTest : public PTP
    {
    public:
        explicit PtpReadTest(struct PtpConfiguration& config)
            : PTP(config)
        { }

        std::uint16_t GetSequenceNumber()
        {
            return syncMsgSequenceNumber_;
        }
        std::chrono::nanoseconds GetPtpSyncIngress()
        {
            return syncMsgIngressTimestamp_;
        }
        std::chrono::nanoseconds GetReceivedGlobalTime()
        {
            return receivedPtpGlobalTime_;
        }
    };

    class DummyMessage : public Message
    {
    public:
        explicit DummyMessage(const std::uint64_t sourceMac)
            : Message(sourceMac)
        { }

        std::array<std::uint8_t, kPtpMessageMaxLength> GetMessageBuffer()
        {
            return data_;
        }

        void SetMessageOriginTimestamp(std::chrono::nanoseconds preciseOriginTimestamp)
        {
            timespec ts = DurationToTimeSpec(preciseOriginTimestamp);
            std::uint64_t sec = static_cast<std::uint64_t>(ts.tv_sec);
            std::uint32_t nsec = static_cast<std::uint32_t>(ts.tv_nsec);
            MemcpyHostToNetwork(data_.begin() + kEthernetHeaderLength + 34, &sec, 6);
            MemcpyHostToNetwork(data_.begin() + kEthernetHeaderLength + 40, &nsec, 4);
        }
    };

    PtpReadTest* ptpRead_;
    DummyMessage* message_;

    void SetUp() override
    {
        struct PtpConfiguration tsyncPtpConfig;
        tsyncPtpConfig.ptpMaster = false;
        tsyncPtpConfig.networkInterface = "lo";
        tsyncPtpConfig.globalTimeTxPeriod = 1;
        tsyncPtpConfig.globalTimePropagationDelay = 0;
        tsyncPtpConfig.messageCompliance = true;
        tsyncPtpConfig.hardwareTimestamping = false;
        tsyncPtpConfig.precisionMeasurement = false;
        tsyncPtpConfig.instanceSpecifier = "TestClock";

        EXPECT_CALL(rawSocketMock, ConfigureRxTimestamping(tsyncPtpConfig.hardwareTimestamping)).Times(1);
        ptpRead_ = new PtpReadTest(tsyncPtpConfig);

        message_ = new DummyMessage(0);
        message_->SetSequenceNumber(1);
    }

    void TearDown() override
    {
        delete ptpRead_;
        delete message_;
    }
};

TEST_F(PtpReadTestSuite, ReadSyncMessageIngressTimestamp)
{
    InSequence readPtpSyncSeq;
    std::chrono::nanoseconds syncIngress = std::chrono::nanoseconds(123456789);
    message_->SetMessageType(MessageType::kSync);
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, 0))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgReferee<0>(message_->GetMessageBuffer()), Return(syncIngress)));
    ptpRead_->ReadPtpSyncMessage();
    EXPECT_EQ(ptpRead_->GetPtpSyncIngress(), syncIngress);
}

TEST_F(PtpReadTestSuite, ReadSyncMessageSequenceNumber)
{
    InSequence readSyncSeqNumSeq;
    message_->SetMessageType(MessageType::kSync);
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, 0))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgReferee<0>(message_->GetMessageBuffer()), Return(std::chrono::nanoseconds(0))));
    ptpRead_->ReadPtpSyncMessage();
    EXPECT_EQ(ptpRead_->GetSequenceNumber(), 1);
}

TEST_F(PtpReadTestSuite, ReadFollowUpMessageGlobalTime)
{
    InSequence readPtpFollowUpSeq;
    std::chrono::nanoseconds preciseOriginTimestamp = std::chrono::nanoseconds(1236);
    message_->SetMessageType(MessageType::kFollowUp);
    message_->SetMessageOriginTimestamp(preciseOriginTimestamp);
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, 0))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgReferee<0>(message_->GetMessageBuffer()), Return(std::chrono::nanoseconds(0))));
    ptpRead_->ReadPtpFollowUpMessage();
    EXPECT_EQ(ptpRead_->GetReceivedGlobalTime(), preciseOriginTimestamp);
}

TEST_F(PtpReadTestSuite, GetPtpClockOffset)
{
    InSequence getPtpOffsetSeq;
    std::chrono::nanoseconds syncIngress = std::chrono::nanoseconds(123456789);
    std::chrono::nanoseconds syncIngressSynchronized = std::chrono::nanoseconds(1235);
    std::chrono::nanoseconds preciseOriginTimestamp = std::chrono::nanoseconds(1236);
    message_->SetMessageType(MessageType::kFollowUp);
    message_->SetMessageOriginTimestamp(std::chrono::nanoseconds(preciseOriginTimestamp));
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, 0))
        .Times(1)
        .WillOnce(testing::DoAll(testing::SetArgReferee<0>(message_->GetMessageBuffer()), Return(syncIngress)));
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, 0))
        .Times(1)
        .WillOnce(testing::DoAll(
            testing::SetArgReferee<0>(message_->GetMessageBuffer()), Return(std::chrono::nanoseconds(0))));
    EXPECT_CALL(clockMock, SyncIngressToSynchronizedSlaveTime(_)).Times(1).WillOnce(Return(syncIngressSynchronized));
    ptpRead_->ReadPtpSyncMessage();
    ptpRead_->ReadPtpFollowUpMessage();
    EXPECT_EQ(ptpRead_->GetPtpClockOffset(), (preciseOriginTimestamp - syncIngressSynchronized));
}

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
