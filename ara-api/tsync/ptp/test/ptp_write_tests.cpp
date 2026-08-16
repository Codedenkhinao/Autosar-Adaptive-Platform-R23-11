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
#include "ara/tsync/ptp/sync_message.h"
#include "ara/tsync/ptp/follow_up_message.h"
#include "raw_socket_mock.h"
#include "clock_mock.h"
#include <chrono>

using ::testing::Return;
using ::testing::_;
using ::testing::InSequence;

namespace ara
{
namespace tsync
{
namespace ptp
{

class PtpWriteTestSuite : public ::testing::Test
{
public:
    RawSocketMock rawSocketMock{};
    ClockMock clockMock{};
    class PtpWriteTest : public PTP
    {
    public:
        explicit PtpWriteTest(struct PtpConfiguration& config)
            : PTP(config)
        { }

        std::uint16_t GetSequenceNumber()
        {
            return syncMsgSequenceNumber_;
        }
        std::chrono::nanoseconds GetPtpSyncEgress()
        {
            return syncMsgEgressTimestamp_;
        }

        std::chrono::nanoseconds GetOriginTimestamp()
        {
            return followUpMsg_->GetPreciseOriginTimestamp();
        }

        std::chrono::nanoseconds GetCorrectionField()
        {
            return followUpMsg_->GetCorrectionField().tNs_;
        }
    };

    PtpWriteTest* ptp_write_;

    void SetUp() override
    {
        struct PtpConfiguration tsyncPtpConfig;
        tsyncPtpConfig.ptpMaster = true;
        tsyncPtpConfig.networkInterface = "lo";
        tsyncPtpConfig.globalTimeTxPeriod = 1;
        tsyncPtpConfig.globalTimePropagationDelay = 0;
        tsyncPtpConfig.messageCompliance = true;
        tsyncPtpConfig.hardwareTimestamping = false;
        tsyncPtpConfig.precisionMeasurement = false;
        tsyncPtpConfig.instanceSpecifier = "TestClock";

        EXPECT_CALL(rawSocketMock, ConfigureTxTimestamping(tsyncPtpConfig.hardwareTimestamping)).Times(1);
        EXPECT_CALL(rawSocketMock, GetMacAddress()).Times(1);
        ptp_write_ = new PtpWriteTest(tsyncPtpConfig);
    }

    void TearDown() override
    {
        delete ptp_write_;
    }
};

TEST_F(PtpWriteTestSuite, WritePtpSyncEgressReadFailure)
{
    InSequence syncEgressReadFailureSeq;
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    EXPECT_CALL(rawSocketMock, IsEgressTimestampReady()).Times(1).WillOnce(Return(0));
    EXPECT_EQ(ptp_write_->GetPtpSyncEgress(), std::chrono::nanoseconds(0));
    ptp_write_->WritePtpSyncMessage();
}

TEST_F(PtpWriteTestSuite, WritePtpSyncEgressReadSuccess)
{
    InSequence writePtpSyncSeq;
    std::chrono::nanoseconds syncEgress = std::chrono::nanoseconds(123456789);
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    EXPECT_CALL(rawSocketMock, IsEgressTimestampReady()).Times(1).WillOnce(Return(1));
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, MSG_ERRQUEUE)).Times(1).WillOnce(Return(syncEgress));
    ptp_write_->WritePtpSyncMessage();
    EXPECT_EQ(ptp_write_->GetPtpSyncEgress(), syncEgress);
}

TEST_F(PtpWriteTestSuite, WritePtpSyncSequenceNumber)
{
    InSequence syncSeqNumSeq;
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    EXPECT_CALL(rawSocketMock, IsEgressTimestampReady()).Times(1).WillOnce(Return(0));
    ptp_write_->WritePtpSyncMessage();
    EXPECT_EQ(ptp_write_->GetSequenceNumber(), 1);
}

TEST_F(PtpWriteTestSuite, WriteFollowUpOriginAndCorrection)
{
    InSequence writePtpFollowUpSeq;
    std::chrono::nanoseconds syncEgress = std::chrono::nanoseconds(123456789);
    std::chrono::nanoseconds syncEgressSynchronized = std::chrono::nanoseconds(1235);
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    EXPECT_CALL(rawSocketMock, IsEgressTimestampReady()).Times(1).WillOnce(Return(1));
    EXPECT_CALL(rawSocketMock, ReceiveMessage(_, MSG_ERRQUEUE)).Times(1).WillOnce(Return(syncEgress));
    EXPECT_CALL(clockMock, SyncEgressToSynchronizedMasterTime(_)).Times(1).WillOnce(Return(syncEgressSynchronized));
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    ptp_write_->WritePtpSyncMessage();
    ptp_write_->WritePtpFollowUpMessage();
    EXPECT_EQ(ptp_write_->GetOriginTimestamp(), ptp_write_->GetPtpSyncEgress());
    EXPECT_EQ(ptp_write_->GetCorrectionField(), std::chrono::nanoseconds(0));
}

TEST_F(PtpWriteTestSuite, WritePtpFollowUpSequenceNumber)
{
    InSequence followUpSeqNumSeq;
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    EXPECT_CALL(rawSocketMock, IsEgressTimestampReady()).Times(1).WillOnce(Return(0));
    EXPECT_CALL(clockMock, SyncEgressToSynchronizedMasterTime(_)).Times(1);
    EXPECT_CALL(rawSocketMock, SendMessage(_, _, _, _)).Times(1);
    ptp_write_->WritePtpSyncMessage();
    ptp_write_->WritePtpFollowUpMessage();
    EXPECT_EQ(ptp_write_->GetSequenceNumber(), 1);
    EXPECT_EQ(ptp_write_->GetSequenceNumber(), 1);
}

}  // namespace ptp
}  // namespace tsync
}  // namespace ara
