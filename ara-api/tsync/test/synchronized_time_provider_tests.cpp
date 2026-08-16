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

#include "ara/tsync/synchronized_time_base_provider.h"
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
class SynchronizedTimeBaseProviderTest : public ::testing::Test
{
public:
    internal::TestClockMock clockMock{};
    internal::ClockDataMock clockDataMock{};
    internal::SpecifierMappingMock specifierMappingMock{};
    std::unique_ptr<SynchronizedTimeBaseProvider> syncProvider_;

    void SetUp() override
    {
        EXPECT_CALL(specifierMappingMock, MappingConstructor(ara::core::InstanceSpecifier("SyncProvider"))).Times(1);
        EXPECT_CALL(clockDataMock, ConfigureReadWrite(ara::core::InstanceSpecifier("SyncProvider"))).Times(1);
        EXPECT_CALL(clockDataMock, SetSyncStatusFlag(SynchronizationStatus::kNotSynchronizedUntilStartup)).Times(1);
        ON_CALL(clockMock, now()).WillByDefault(Return(internal::Clock::time_point(std::chrono::nanoseconds::zero())));
        syncProvider_ = std::make_unique<SynchronizedTimeBaseProvider>(ara::core::InstanceSpecifier("SyncProvider"));
        ON_CALL(clockDataMock, GetSyncStatusFlag())
            .WillByDefault(Return(SynchronizationStatus::kNotSynchronizedUntilStartup));
        ON_CALL(clockDataMock, GetUpdateCounter()).WillByDefault(Return(0));
    }
};

TEST_F(SynchronizedTimeBaseProviderTest, GetRateDeviationDefault)
{
    EXPECT_EQ(syncProvider_->GetRateDeviation(), 0.0);
}

TEST_F(SynchronizedTimeBaseProviderTest, GetCurrentTimeDefault)
{
    InSequence getCurrentTimeDefaultSeq;
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).Times(1);
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).Times(1);
    EXPECT_CALL(clockMock, now()).Times(1);
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    EXPECT_EQ(syncProvider_->GetCurrentTime(), Timestamp(std::chrono::nanoseconds::zero()));
}

TEST_F(SynchronizedTimeBaseProviderTest, SetTime)
{
    InSequence set_time_default_seq;
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(100))));
    EXPECT_CALL(clockDataMock, SetLatestClockValue(100, 123456)).Times(1);
    EXPECT_CALL(clockDataMock, GetUpdateCounter()).WillOnce(Return(0));
    EXPECT_CALL(clockDataMock, SetUpdateCounter(1)).Times(1);
    EXPECT_CALL(clockDataMock, SetSyncStatusFlag(SynchronizationStatus::kSynchronized)).Times(1);
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    syncProvider_->SetTime(Timestamp(std::chrono::nanoseconds(123456)));
}

TEST_F(SynchronizedTimeBaseProviderTest, updateTime)
{
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(100))));
    EXPECT_CALL(clockDataMock, SetLatestClockValue(100, 123456)).Times(1);
    EXPECT_CALL(clockDataMock, GetUpdateCounter()).WillOnce(Return(0));
    EXPECT_CALL(clockDataMock, SetUpdateCounter(1)).Times(1);
    EXPECT_CALL(clockDataMock, SetSyncStatusFlag(SynchronizationStatus::kSynchronized)).Times(1);
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    syncProvider_->UpdateTime(Timestamp(std::chrono::nanoseconds(123456)));
}

TEST_F(SynchronizedTimeBaseProviderTest, GetCurrentTime)
{
    InSequence get_current_time_seq;
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockDataMock, GetLatestClockValue());
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate());
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(100))));
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    EXPECT_EQ(syncProvider_->GetCurrentTime().time_since_epoch(), std::chrono::nanoseconds(100));
}

TEST_F(SynchronizedTimeBaseProviderTest, SetAndGetRateCorrection)
{
    syncProvider_->SetRateCorrection(0.5);
    EXPECT_EQ(syncProvider_->GetRateDeviation(), 1 - 0.5);
}

TEST_F(SynchronizedTimeBaseProviderTest, GetCurrentTimeCalculation)
{
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(200))));
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).WillOnce(Return(123456));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    EXPECT_EQ(syncProvider_->GetCurrentTime().time_since_epoch(), std::chrono::nanoseconds(123556));
}

TEST_F(SynchronizedTimeBaseProviderTest, GetTimeCalculationWithRateCorrection)
{
    syncProvider_->SetRateCorrection(2.0);
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(200))));
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).WillOnce(Return(123456));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    EXPECT_EQ(syncProvider_->GetCurrentTime().time_since_epoch(), std::chrono::nanoseconds(123656));
}

TEST_F(SynchronizedTimeBaseProviderTest, MultipleTimeProvidersDifferentTime)
{
    EXPECT_CALL(specifierMappingMock, MappingConstructor(_)).Times(1);
    EXPECT_CALL(clockDataMock, ConfigureReadWrite(_)).Times(1);
    EXPECT_CALL(clockDataMock, SetSyncStatusFlag(SynchronizationStatus::kNotSynchronizedUntilStartup)).Times(1);
    std::unique_ptr<SynchronizedTimeBaseProvider> syncProvider1
        = std::make_unique<SynchronizedTimeBaseProvider>(ara::core::InstanceSpecifier("SyncProvider1"));
    EXPECT_CALL(clockDataMock, lock()).Times(2);
    EXPECT_CALL(clockMock, now()).Times(2);
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).Times(2).WillOnce(Return(0)).WillOnce(Return(123456));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).Times(2).WillOnce(Return(0)).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, unlock()).Times(2);
    EXPECT_NE(syncProvider_->GetCurrentTime().time_since_epoch(), syncProvider1->GetCurrentTime().time_since_epoch());
}

TEST_F(SynchronizedTimeBaseProviderTest, MoveConstructorRateCorrectionTest)
{
    double syncProviderRateDeviation = syncProvider_->GetRateDeviation();
    std::unique_ptr<SynchronizedTimeBaseProvider> syncProvider = std::move(syncProvider_);
    EXPECT_EQ(syncProviderRateDeviation, syncProvider->GetRateDeviation());
}

TEST_F(SynchronizedTimeBaseProviderTest, MoveConstructorClockDataTest)
{
    EXPECT_CALL(clockDataMock, lock()).Times(1);
    EXPECT_CALL(clockMock, now()).WillOnce(Return(internal::Clock::time_point(std::chrono::nanoseconds(200))));
    EXPECT_CALL(clockDataMock, GetLatestClockValue()).WillOnce(Return(123456));
    EXPECT_CALL(clockDataMock, GetLatestClockUpdate()).WillOnce(Return(100));
    EXPECT_CALL(clockDataMock, unlock()).Times(1);
    std::unique_ptr<SynchronizedTimeBaseProvider> syncProvider = std::move(syncProvider_);
    EXPECT_EQ(syncProvider->GetCurrentTime().time_since_epoch(), std::chrono::nanoseconds(123556));
}

}  // namespace tsync
}  // namespace ara
