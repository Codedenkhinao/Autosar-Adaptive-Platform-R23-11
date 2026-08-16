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

#include <memory>
using std::make_unique;

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "common/work_unit.h"
using ara::diag::common::WorkUnit;
#include "common/thread_pool.h"
using ara::diag::common::ThreadPool;

using ::testing::An;

class TestThreadPool : public ThreadPool
{
public:
    using ThreadPool::ThreadPool;
    virtual ~TestThreadPool() = default;

    using ThreadPool::WorkOne;

    auto Capacity() const
    {
        return threads_.size();
    }

    bool IsRunning() const
    {
        return running_;
    }

    auto WorkQueueSize() const
    {
        return work_queue_.size();
    }
};

struct ThreadPoolTestFixture
    : ara::diag::internal::test::DiagBaseTest
    , ::testing::WithParamInterface<unsigned>
{
public:
    std::unique_ptr<TestThreadPool> pool_;

    void SetUp()
    {
        pool_ = std::make_unique<TestThreadPool>(GetParam());
    }

    void TearDown()
    {
        EXPECT_NO_THROW(pool_->Stop());
    }
};

class WorkUnitMock : public WorkUnit
{
public:
    MOCK_METHOD0(Run, void(void));
    MOCK_CONST_METHOD1(PrintToStream, void(ara::log::LogStream&));
};

TEST_P(ThreadPoolTestFixture, Capacity)
{
    EXPECT_EQ(pool_->Capacity(), GetParam());
}

TEST_P(ThreadPoolTestFixture, NoInitialWork)
{
    EXPECT_TRUE(pool_->IsEmpty());
}

TEST_P(ThreadPoolTestFixture, Lifecycle)
{
    EXPECT_TRUE(pool_->IsRunning());
    EXPECT_NO_THROW(pool_->Stop());
    EXPECT_FALSE(pool_->IsRunning());
    EXPECT_NO_THROW(pool_->Stop());
    EXPECT_FALSE(pool_->IsRunning());
}

INSTANTIATE_TEST_CASE_P(ThreadPoolTestFixture, ThreadPoolTestFixture, ::testing::Range(0u, 3u));

struct ThreadPoolTest : ara::diag::internal::test::DiagBaseTest
{ };

TEST_F(ThreadPoolTest, SubmitWork)
{
    TestThreadPool pool(0);

    // Make a typesafe pointer
    WorkUnitMock* work_unit = new WorkUnitMock();
    // put under shared pointer control
    WorkUnit::Ptr work_unit_ptr(work_unit);

    EXPECT_CALL(*work_unit, Run()).Times(2);

    EXPECT_EQ(pool.WorkQueueSize(), 0u);
    EXPECT_NO_THROW(pool.SubmitWork(work_unit_ptr));
    EXPECT_EQ(pool.WorkQueueSize(), 1u);
    EXPECT_NO_THROW(pool.SubmitWork(work_unit_ptr));
    EXPECT_EQ(pool.WorkQueueSize(), 2u);
    EXPECT_NO_THROW(pool.WorkOne());
    EXPECT_EQ(pool.WorkQueueSize(), 1u);
    EXPECT_NO_THROW(pool.WorkOne());
    EXPECT_EQ(pool.WorkQueueSize(), 0u);
}

TEST_F(ThreadPoolTest, StdException)
{
    TestThreadPool pool(0);

    // Make a typesafe pointer
    WorkUnitMock* work_unit = new WorkUnitMock();
    // put under shared pointer control
    WorkUnit::Ptr work_unit_ptr(work_unit);

    EXPECT_CALL(*work_unit, Run()).WillOnce(::testing::Throw(std::exception()));
    // just the expected call can be tested at this point because the LogStream is flushed can't be
    // read out here
    EXPECT_CALL(*work_unit, PrintToStream(An<ara::log::LogStream&>())).Times(1);

    EXPECT_NO_THROW(pool.SubmitWork(work_unit_ptr));
    EXPECT_NO_THROW(pool.WorkOne());
}

TEST_F(ThreadPoolTest, OtherException)
{
    TestThreadPool pool(0);

    // Make a typesafe pointer
    WorkUnitMock* work_unit = new WorkUnitMock();
    // put under shared pointer control
    WorkUnit::Ptr work_unit_ptr(work_unit);

    EXPECT_CALL(*work_unit, Run()).WillOnce(::testing::Throw(std::exception()));
    // just the expected call can be tested at this point because the LogStream is flushed can't be
    // read out here
    EXPECT_CALL(*work_unit, PrintToStream(An<ara::log::LogStream&>())).Times(1);

    EXPECT_NO_THROW(pool.SubmitWork(work_unit_ptr));
    EXPECT_NO_THROW(pool.WorkOne());
}
