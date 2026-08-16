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

#include "ara/phm/alive_supervision.h"

namespace ara
{
namespace phm
{

void AliveSupervision::TimerHandler(const boost::system::error_code& error)
{
    if (!error) {
        logger_.LogInfo() << "    Alive Reference Cycle completed";
        if (cyclesCounter_ >= (expectedAliveIndications_ - minMargin_)
            && cyclesCounter_ <= (expectedAliveIndications_ + maxMargin_)) {
            supervisionStatus_ = Status::CORRECT;
            logger_.LogInfo() << "        Cycles within margin - counted " << cyclesCounter_
                              << " cycles (expected: " << expectedAliveIndications_ << "; minMargin: " << minMargin_
                              << "; maxMargin: " << maxMargin_ << ")";
        } else {
            supervisionStatus_ = Status::INCORRECT;
            logger_.LogInfo() << "        Cycles out of bounds - counted " << cyclesCounter_
                              << " cycles (expected: " << expectedAliveIndications_ << "; minMargin: " << minMargin_
                              << "; maxMargin: " << maxMargin_ << ")";
        }
    } else {
        logger_.LogError() << "Alive Supervision Timer Handler error:" << error.message();
    }
}

bool AliveSupervision::IsNewInstance(const ProcessId pid)
{
    static ProcessId lastInstance = 0;

    if (lastInstance != pid) {
        lastInstance = pid;
        return true;
    } else {
        return false;
    }
}

bool AliveSupervision::NextCheckpointReached(const SupervisionCheckpoint& checkpoint, const ProcessId pid)
{
    bool relevant = true;
    // check SupervisionCheckpoint to process Association
    //@uptrace{SWS_PHM_01229}
    bool processRelevant = CheckProcessAssociation(pid, checkpoint.process_);

    if ((checkpoint == checkpoint_) && processRelevant) {  // expected checkpoint
        // @uptrace{ASWS_HM_00083, 9852740bd165d530576327a2627eb65452addc9b}
        if (IsNewInstance(pid)) {  // not started yet
            StartSupervision();
        }
        // evaluate result
        auto duration = std::chrono::duration_cast<DurationMillis>(Clock::now() - supervisionCycleStartTime_);
        if (duration < aliveReferenceCycle_) {  // in time
            cyclesCounter_++;
            logger_.LogInfo() << "    Cycle " << cyclesCounter_ << " detected after " << duration.count() << "ms";
            if (cyclesCounter_ > (expectedAliveIndications_ + maxMargin_)) {
                logger_.LogInfo() << "    Already too many alive indications - continue anyways";
                supervisionStatus_ = Status::INCORRECT;
            }
        } else {  // already expired
            logger_.LogInfo() << "    Already expired - cycle duration: " << duration.count() << "ms";
        }
    } else {  // undefined checkpoint
        relevant = false;  // nothing
    }
    return relevant;
}

void AliveSupervision::StartSupervision()
{
    cyclesCounter_ = 0;
    supervisionCycleStartTime_ = Clock::now();
    SetTimer(aliveReferenceCycle_);
}

void AliveSupervision::StopSupervision()
{
    CancelTimer();
}

AliveSupervision::AliveSupervision(ara::log::Logger& logger,
    DurationMillis aliveReferenceCycle,
    std::uint32_t expectedAliveIndications,
    std::uint32_t maxMargin,
    std::uint32_t minMargin,
    SupervisionCheckpoint checkpoint)
    : TemporalSupervision(logger)
    , aliveReferenceCycle_{aliveReferenceCycle}
    , expectedAliveIndications_{expectedAliveIndications}
    , maxMargin_{maxMargin}
    , minMargin_{minMargin}
    , checkpoint_{checkpoint}
    , cyclesCounter_{0}
{ }

AliveSupervision::~AliveSupervision()
{ }

}  // namespace phm
}  // namespace ara
