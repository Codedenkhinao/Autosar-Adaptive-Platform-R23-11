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

#include "gtest/gtest.h"

#include "chrono"
#include "thread"
#include "ara/log/logger.h"

#include "ara/phm/deadline_supervision.h"
#include "ara/phm/types.h"

namespace ara
{
namespace phm
{

#include "ara/phm/async_handler_service.h"

extern ProcessId pid;
boost::system::error_code errorCode;
static void handler(const boost::system::error_code& error)
{
    errorCode = error;
}

TEST(Handler, Create)
{
    AsyncHandlerService ahs;

    using Clock = std::chrono::high_resolution_clock;
    using HighResolutionTimer = boost::asio::basic_waitable_timer<Clock>;
    using DurationMillis = std::chrono::milliseconds;

    HighResolutionTimer timer(*(ahs.GetIoService()));
    timer.expires_from_now(DurationMillis(20));
    timer.async_wait(handler);
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    EXPECT_EQ(boost::system::errc::success, errorCode);
}

SupervisionCheckpoint sourceCheckpoint("RPort_0", "SwComponentPrototype_0", 0, "apd-phm-testlocalsupervision");
SupervisionCheckpoint targetCheckpoint("RPort_0", "SwComponentPrototype_0", 1, "apd-phm-testlocalsupervision");

TEST(DeadlineSupervision, InitialStatus)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::CORRECT, ds->GetSupervisionStatus());
}

TEST(DeadlineSupervision, TooEarly)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ds->NextCheckpointReached(targetCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::INCORRECT, ds->GetSupervisionStatus());
}

TEST(DeadlineSupervision, InTime)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ds->NextCheckpointReached(targetCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::CORRECT, ds->GetSupervisionStatus());
    // result still the same after timeout?
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(DeadlineSupervision::Status::CORRECT, ds->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00228, e34f9acc1bbd515ccadba809525214c3b50b09de}
TEST(DeadlineSupervision, TooLate)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(70));
    ds->NextCheckpointReached(targetCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::INCORRECT, ds->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00228, e34f9acc1bbd515ccadba809525214c3b50b09de}
TEST(DeadlineSupervision, TooLateExpiry)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(70));
    EXPECT_EQ(DeadlineSupervision::Status::INCORRECT, ds->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00354, 9545bbfd0c5c2222beace9e7a13346c93ff919e3}
TEST(DeadlineSupervision, TargetBeforeSource)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(targetCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::CORRECT, ds->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00354, 9545bbfd0c5c2222beace9e7a13346c93ff919e3}
TEST(DeadlineSupervision, TwoTimesTargetBeforeSource)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(targetCheckpoint, pid);
    ds->NextCheckpointReached(targetCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::CORRECT, ds->GetSupervisionStatus());
}

/// @uptrace{ASWS_HM_00229, 77b4cdc0f1ec2ac792932f02b61de492c40bf30d}
TEST(DeadlineSupervision, TwoTimesSourceBeforeTarget)
{
    std::shared_ptr<DeadlineSupervision> ds
        = std::make_shared<DeadlineSupervision>(ara::log::CreateLogger("PHM", "PHM context"),
            std::chrono::milliseconds(60),
            std::chrono::milliseconds(40),
            sourceCheckpoint,
            targetCheckpoint);
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ds->NextCheckpointReached(sourceCheckpoint, pid);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    ds->NextCheckpointReached(targetCheckpoint, pid);
    EXPECT_EQ(DeadlineSupervision::Status::INCORRECT, ds->GetSupervisionStatus());
}

}  // namespace phm
}  // namespace ara
