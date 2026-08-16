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

#include "ara/phm/deadline_supervision.h"
#include <boost/system/system_error.hpp>
#include <fstream>
#include <boost/algorithm/string.hpp>
namespace ara
{
namespace phm
{

void DeadlineSupervision::TimerHandler(const boost::system::error_code& error)
{
    if (!error) {
        auto duration = std::chrono::duration_cast<DurationMillis>(Clock::now() - supervisionCycleStartTime_);
        logger_.LogInfo() << "    Timer expired, Duration: " << duration.count() << "ms";
        supervisionStatus_ = Status::INCORRECT;
    } else {
        logger_.LogError() << "Deadline Supervision Timer Handler error:" << error.message();
    }
}

bool DeadlineSupervision::NextCheckpointReached(const SupervisionCheckpoint& checkpoint, const ProcessId pid)
{
    (void)pid;
    bool relevant = true;
    // check SupervisionCheckpoint to process Association
    //@uptrace{SWS_PHM_01229}
    bool processRelevant = CheckProcessAssociation(pid, checkpoint.process_);

    if (checkpoint == sourceCheckpoint_ && processRelevant) {  // source checkpoint
        // @uptrace{ASWS_HM_00299, ab9249960f78eccc1f7489e74681ff012b7ac7df}
        supervisionCycleStartTime_ = Clock::now();
        SetTimer(maxDelay_);
        ++supervisionActiveCounter_;
    } else if (1 == supervisionActiveCounter_ && checkpoint == targetCheckpoint_
        && processRelevant) {  // plausibility check for target
        CancelTimer();
        auto duration = std::chrono::duration_cast<DurationMillis>(Clock::now() - supervisionCycleStartTime_);
        if (duration < minDelay_) {  // too early
            logger_.LogInfo() << "    Target too early, Duration: " << duration.count() << "ms";
            supervisionStatus_ = Status::INCORRECT;
        } else if (duration <= maxDelay_) {  // in time
            logger_.LogInfo() << "    Target in time, Duration: " << duration.count() << "ms";
            supervisionStatus_ = Status::CORRECT;
        } else {  // too late
            logger_.LogInfo() << "    Target too late, Duration: " << duration.count() << "ms";
            // should be set by timer handler, anyways:
            supervisionStatus_ = Status::INCORRECT;
        }
        supervisionActiveCounter_ = 0;
    } else if (supervisionActiveCounter_ > 1) {
        supervisionStatus_ = Status::INCORRECT;
    } else {  // undefined checkpoint
        relevant = false;  // nothing
    }
    return relevant;
}

DeadlineSupervision::DeadlineSupervision(ara::log::Logger& logger,
    DurationMillis maxDelay,
    DurationMillis minDelay,
    SupervisionCheckpoint sourceCheckpoint,
    SupervisionCheckpoint targetCheckpoint)
    : TemporalSupervision(logger)
    , supervisionActiveCounter_{0}
    , maxDelay_{maxDelay}
    , minDelay_{minDelay}
    , sourceCheckpoint_{sourceCheckpoint}
    , targetCheckpoint_{targetCheckpoint}
{ }

DeadlineSupervision::~DeadlineSupervision()
{ }

}  // namespace phm
}  // namespace ara
