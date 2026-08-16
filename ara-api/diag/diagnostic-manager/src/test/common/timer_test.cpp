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

#include <thread>

#include "gtest/gtest.h"
#include "diag_base_test.h"

#include "common/timer.h"

namespace ara
{
namespace diag
{
namespace common
{

struct TimerFixture : ara::diag::internal::test::DiagBaseTest
{
    int timer_fire_count_;

    void timer_handler()
    {
        ++timer_fire_count_;
    }

    Timer t_;

    TimerFixture()
        : timer_fire_count_(0)
        , t_([this](const boost::any& /*ignored*/) { timer_handler(); })
    { }
};

TEST_F(TimerFixture, StopStopped)
{
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_NO_THROW(t_.Stop());
    EXPECT_FALSE(t_.IsRunning());
}

TEST_F(TimerFixture, Oneshot)
{
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);
    Timer::Clock::duration duration{std::chrono::milliseconds(100)};
    t_.StartOnce(duration);
    EXPECT_TRUE(t_.IsRunning());

    // Wait for 3 periods
    Timer::Clock::duration multiple_durations{duration * 3};
    while (timer_fire_count_ == 0) {
        std::this_thread::sleep_for(multiple_durations);
    }

    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 1);
}

TEST_F(TimerFixture, StopOneshot)
{
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);
    Timer::Clock::duration duration{std::chrono::milliseconds(100)};
    t_.StartOnce(duration);
    EXPECT_TRUE(t_.IsRunning());

    // Wait for half the period
    Timer::Clock::duration multiple_durations{duration / 2};
    std::this_thread::sleep_for(multiple_durations);

    EXPECT_NO_THROW(t_.Stop());

    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);

    // Wait for another period
    std::this_thread::sleep_for(duration);

    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);
}

TEST_F(TimerFixture, PeriodicImmediate)
{
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);
    Timer::Clock::duration duration{std::chrono::milliseconds(90)};
    t_.StartPeriodicImmediate(duration);

    // Wait for 1 Second
    std::this_thread::sleep_for(std::chrono::seconds(1));

    EXPECT_NO_THROW(t_.Stop());
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 12);
}

TEST_F(TimerFixture, PeriodicDelayed)
{
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);
    Timer::Clock::duration duration{std::chrono::milliseconds(90)};
    t_.StartPeriodicDelayed(duration);

    // Wait for 1 Second
    std::this_thread::sleep_for(std::chrono::seconds(1));

    EXPECT_NO_THROW(t_.Stop());
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 11);
}

TEST_F(TimerFixture, StopPeriodicImmediate)
{
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 0);
    Timer::Clock::duration duration{std::chrono::milliseconds(90)};
    t_.StartPeriodicImmediate(duration);
    EXPECT_TRUE(t_.IsRunning());

    // Wait for 2 periods
    Timer::Clock::duration multiple_durations{duration / 7};
    while (timer_fire_count_ < 2) {
        std::this_thread::sleep_for(multiple_durations);
    }
    EXPECT_EQ(timer_fire_count_, 2);
    EXPECT_TRUE(t_.IsRunning());
    EXPECT_NO_THROW(t_.Stop());
    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 2);

    // Wait for another 3 Periods
    multiple_durations = duration * 3;
    std::this_thread::sleep_for(multiple_durations);

    EXPECT_FALSE(t_.IsRunning());
    EXPECT_EQ(timer_fire_count_, 2);
}

} /* namespace common */
} /* namespace diag */
} /* namespace ara */
