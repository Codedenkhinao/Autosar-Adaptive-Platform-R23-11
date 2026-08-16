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

#include "common/timer.h"

namespace ara
{
namespace diag
{
namespace common
{

Timer::Timer(TimerHandler timer_handler)
    : timer_handler_(timer_handler)
    , mode_(Timer::Mode::kOneshot)
    , exit_requested_(false)
    , running_(false)
{
    thread_ = std::thread(&Timer::Run, this);
}

Timer::~Timer()
{
    exit_requested_ = true;
    Stop();
    // Lift the thread out of its waiting state
    condition_variable_.notify_all();
    thread_.join();
}

void Timer::StartOnce(Timer::Clock::duration timeout, const boost::any& userdata)
{
    std::unique_lock<std::mutex> lock(mutex_);
    mode_ = kOneshot;
    next_expiry_point_ = Clock::now() + timeout;
    user_data_ = userdata;
    running_ = true;
    condition_variable_.notify_all();
}

void Timer::StartPeriodicImmediate(Timer::Clock::duration period, const boost::any& userdata)
{
    std::unique_lock<std::mutex> lock(mutex_);
    mode_ = kPeriodic;
    next_expiry_point_ = Clock::now();
    period_ = period;
    user_data_ = userdata;
    running_ = true;
    condition_variable_.notify_all();
}

void Timer::StartPeriodicDelayed(Timer::Clock::duration period, const boost::any& userdata)
{
    std::unique_lock<std::mutex> lock(mutex_);
    mode_ = kPeriodic;
    next_expiry_point_ = Clock::now() + period;
    period_ = period;
    user_data_ = userdata;
    running_ = true;
    condition_variable_.notify_all();
}

void Timer::Run()
{
    std::unique_lock<std::mutex> lock(mutex_);
    while (!exit_requested_) {
        // Block until timer expires or timer is started again
        if (running_) {
            condition_variable_.wait_until(lock, next_expiry_point_);
        } else {
            condition_variable_.wait(lock);
        }

        // Timer was woken. Determine why.
        if (running_) {
            if (next_expiry_point_ <= Clock::now()) {
                // Unlock the mutex during a potentially long-running operation
                lock.unlock();
                timer_handler_(user_data_);
                lock.lock();
                // Determine if we have to set the timer again
                if (kOneshot == mode_) {
                    running_ = false;
                } else {
                    next_expiry_point_ += period_;
                }
            }
        }
    }
}

} /* namespace common */
} /* namespace diag */
} /* namespace ara */
