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

#include "ara/tsync/internal/clock_data.h"
#include "ara/tsync/internal/time_base_type.h"
#include "ara/tsync/timestamp.h"
#include "test_clock.h"
#include "raw_clock_mock.h"
#include "specifier_mapping_mock.h"

#include <chrono>
#include <iostream>

using ::testing::Invoke;
using ::testing::Return;
using ::testing::_;

namespace ara
{
namespace tsync
{
namespace internal
{

using namespace std::chrono;

class ClockDataTest : public ::testing::Test
{
public:
    TestClockMock clockMock_{};
    RawClockMock rawClockMock_{};
    SpecifierMappingMock specifierMappingMock{};

    ClockData clockData_;
    RawClockData rawClockData_;

    // this is needed to reset the 'thread_local static std::atomic_uchar m_counter' of the clock data
    struct MutexResetHelper : public ClockDataImpl
    {
        void reset()
        {
            counter_ = 0;
        }
    };

    void SetUp() override
    {
        ON_CALL(clockMock_, now()).WillByDefault(Return(Clock::time_point(nanoseconds::zero())));
    }

    void TearDown() override
    {
        MutexResetHelper helper;
        helper.reset();
    }
};

TEST_F(ClockDataTest, GetUpdateCounterDefault)
{
    EXPECT_CALL(rawClockMock_, ReadData())
        .Times(2)
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }))
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetUpdateCounter(), 0);
    }

    rawClockData_.SetUpdateCounter(42);
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetUpdateCounter(), 42);
    }
}

TEST_F(ClockDataTest, GetpdateCounterWithoutLock)
{
    // without lock the internal buffer isn't updated and  although setUpdateCounter(42) has been called, the
    // getUpdateCounter() should return 0.
    rawClockData_.SetUpdateCounter(42);
    EXPECT_EQ(clockData_.GetUpdateCounter(), 0);
}

TEST_F(ClockDataTest, GetUpdateCounterWithLock)
{
    EXPECT_CALL(rawClockMock_, ReadData())
        .Times(2)
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }))
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetUpdateCounter(), 0);
    }

    rawClockData_.SetUpdateCounter(5);
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetUpdateCounter(), 5);
    }
}

TEST_F(ClockDataTest, GetSyncStatusFlag)
{
    EXPECT_CALL(rawClockMock_, ReadData())
        .Times(2)
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }))
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetSyncStatusFlag(), SynchronizationStatus::kNotSynchronizedUntilStartup);
    }

    rawClockData_.SetSyncStatusFlag(static_cast<std::uint32_t>(SynchronizationStatus::kSynchronized));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetSyncStatusFlag(), SynchronizationStatus::kSynchronized);
    }
}

TEST_F(ClockDataTest, SetSyncStatusFlag)
{
    EXPECT_CALL(rawClockMock_, ReadData()).WillOnce(Return(rawClockData_));
    EXPECT_CALL(rawClockMock_, WriteData(_)).WillOnce(Invoke([](const RawClockData& rawClockData) {
        EXPECT_EQ(rawClockData.GetSyncStatusFlag(), static_cast<std::uint32_t>(SynchronizationStatus::kSynchToGateway));
    }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        clockData_.SetSyncStatusFlag(SynchronizationStatus::kSynchToGateway);
        // data will be written when the lock gets out of scope
    }
}

TEST_F(ClockDataTest, GetLatestClockUpdate)
{
    EXPECT_CALL(rawClockMock_, ReadData())
        .Times(2)
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }))
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetLatestClockUpdate().time_since_epoch(), Clock::time_point::duration::zero());
    }

    rawClockData_.SetLatestClockValue(
        std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::seconds(42)).count(), 0);
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(
            std::chrono::duration_cast<std::chrono::seconds>(clockData_.GetLatestClockUpdate().time_since_epoch()),
            std::chrono::seconds(42));
    }
}

TEST_F(ClockDataTest, GetLatestClockValue)
{
    EXPECT_CALL(rawClockMock_, ReadData())
        .Times(2)
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }))
        .WillOnce(testing::Invoke([this]() { return this->rawClockData_; }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(clockData_.GetLatestClockValue().time_since_epoch(), Clock::time_point::duration::zero());
    }

    rawClockData_.SetLatestClockValue(
        0, std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::seconds(5)).count());
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        EXPECT_EQ(std::chrono::duration_cast<std::chrono::seconds>(clockData_.GetLatestClockValue().time_since_epoch()),
            std::chrono::seconds(5));
    }
}

TEST_F(ClockDataTest, SetLatestClockValue)
{
    EXPECT_CALL(rawClockMock_, ReadData()).WillOnce(Return(rawClockData_));
    EXPECT_CALL(rawClockMock_, WriteData(_)).WillOnce(Invoke([](const RawClockData& rawClockData) {
        EXPECT_EQ(rawClockData.GetLatestClockUpdate(),
            std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::seconds(2)).count());
        EXPECT_EQ(rawClockData.GetLatestClockValue(),
            std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::seconds(3)).count());
    }));
    {
        // lock to use
        std::lock_guard<ClockData> lock(clockData_);
        clockData_.SetLatestClockValue(Timestamp(std::chrono::seconds(2)), Timestamp(std::chrono::seconds(3)));
    }
}

TEST_F(ClockDataTest, LockTwiceReadOnce)
{
    EXPECT_CALL(rawClockMock_, ReadData()).WillOnce(Return(rawClockData_));
    {
        // lock to use
        std::lock_guard<ClockData> lockOuter(clockData_);
        {
            // try to lock it again
            std::lock_guard<ClockData> lockInner(clockData_);
        }
    }
}

TEST_F(ClockDataTest, LockTwiceWriteOnce)
{
    EXPECT_CALL(rawClockMock_, ReadData()).WillOnce(Return(rawClockData_));
    {
        // lock to use
        std::lock_guard<ClockData> lockOuter(clockData_);
        clockData_.SetSyncStatusFlag(SynchronizationStatus::kSynchronized);
        {
            // try to lock it again lock to use
            std::lock_guard<ClockData> lockInner(clockData_);
            clockData_.SetUpdateCounter(11);
        }
        /* expect writeData() to be called by the outer lock going out of scope */
        EXPECT_CALL(rawClockMock_, WriteData(_)).WillOnce(Invoke([](const RawClockData& rawClockData) {
            EXPECT_EQ(rawClockData.GetUpdateCounter(), 11);
            EXPECT_EQ(
                rawClockData.GetSyncStatusFlag(), static_cast<std::uint32_t>(SynchronizationStatus::kSynchronized));
        }));
    }
}

}  // namespace internal
}  // namespace tsync
}  // namespace ara
