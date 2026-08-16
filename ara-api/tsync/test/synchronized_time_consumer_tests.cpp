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

#include "ara/tsync/synchronized_time_base_consumer.h"
#include "ara/tsync/synchronized_time_base_status.h"
#include "ara/tsync/internal/time_base_type.h"
#include "ara/core/instance_specifier.h"
#include "specifier_mapping_mock.h"
#include "clock_data_mock.h"
#include "test_clock.h"
#include "ara/core/vector.h"
#include <chrono>
#include <memory>

using ::testing::Return;
using ::testing::_;
using ::testing::InSequence;

namespace ara
{
namespace tsync
{

class SynchronizedTimeBaseConsumerTest : public ::testing::Test
{
public:
    internal::TestClockMock clockMock{};
    internal::ClockDataMock clockDataMock{};
    internal::SpecifierMappingMock specifierMappingMock{};
    std::unique_ptr<SynchronizedTimeBaseConsumer> syncConsumer_;

    void SetUp() override
    {
        EXPECT_CALL(clockDataMock, ConfigureReadOnly(ara::core::InstanceSpecifier("SyncConsumer"))).Times(1);
        ON_CALL(clockMock, now()).WillByDefault(Return(internal::Clock::time_point(std::chrono::nanoseconds::zero())));
        syncConsumer_ = std::make_unique<SynchronizedTimeBaseConsumer>(ara::core::InstanceSpecifier("SyncConsumer"));
    }
    void TearDown() override
    { }
};

TEST_F(SynchronizedTimeBaseConsumerTest, GetRateDeviationDefault)
{
    EXPECT_EQ(syncConsumer_->GetRateDeviation(), 0.0);
}

TEST_F(SynchronizedTimeBaseConsumerTest, set_and_getRateCorrection)
{
    EXPECT_EQ(syncConsumer_->GetRateDeviation(), 0);
}

TEST_F(SynchronizedTimeBaseConsumerTest, GetCurrentTimeDefault)
{
    InSequence getCurrentTimeDefaultSeq;
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).Times(1);
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).Times(1);
    EXPECT_CALL(clockMock, now()).Times(1);
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    EXPECT_EQ(syncConsumer_->GetCurrentTime(), Timestamp(std::chrono::nanoseconds::zero()));
}

TEST_F(SynchronizedTimeBaseConsumerTest, GetTimeWithStatus)
{
    EXPECT_CALL(clockDataMock, lock()).Times(2);
    EXPECT_CALL(clockDataMock, GetSyncStatusFlag()).Times(1);
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).WillOnce(Return(100));
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(123456))));
    EXPECT_CALL(clockDataMock, unlock()).Times(2);
    SynchronizedTimeBaseStatus syncConsumerTbs = syncConsumer_->GetTimeWithStatus();
    SynchronizationStatus syncConsumerTbsStatus = syncConsumerTbs.GetSynchronizationStatus();
    EXPECT_EQ(syncConsumerTbs.GetCreationTime().time_since_epoch(), std::chrono::nanoseconds(123456));
    EXPECT_EQ(syncConsumerTbsStatus, SynchronizationStatus::kNotSynchronizedUntilStartup);
}

TEST_F(SynchronizedTimeBaseConsumerTest, MultipleTimeConsumersDifferentTime)
{
    EXPECT_CALL(clockDataMock, ConfigureReadOnly(_)).Times(1);
    std::unique_ptr<SynchronizedTimeBaseConsumer> syncConsumer1
        = std::make_unique<SynchronizedTimeBaseConsumer>(ara::core::InstanceSpecifier("SyncConsumer1"));
    EXPECT_CALL(clockDataMock, lock()).Times(2);
    EXPECT_CALL(clockMock, now()).Times(2);
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).Times(2).WillOnce(Return(0)).WillOnce(Return(123456));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).Times(2).WillOnce(Return(0)).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, unlock()).Times(2);
    EXPECT_NE(syncConsumer_->GetCurrentTime().time_since_epoch(), syncConsumer1->GetCurrentTime().time_since_epoch());
}

TEST_F(SynchronizedTimeBaseConsumerTest, moveConstructorRateCorrectionTest)
{
    double syncConsumerRateDeviation = syncConsumer_->GetRateDeviation();
    std::unique_ptr<SynchronizedTimeBaseConsumer> syncConsumer = std::move(syncConsumer_);
    EXPECT_EQ(syncConsumerRateDeviation, syncConsumer->GetRateDeviation());
}

TEST_F(SynchronizedTimeBaseConsumerTest, MoveConstructorClockDataTest)
{
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(200))));
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).WillOnce(Return(123456));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    std::unique_ptr<SynchronizedTimeBaseConsumer> syncConsumer = std::move(syncConsumer_);
    EXPECT_EQ(syncConsumer->GetCurrentTime().time_since_epoch(), std::chrono::nanoseconds(123556));
}

}  // namespace tsync
}  // namespace ara
