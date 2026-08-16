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

#include "ara/phm/logical_supervision.h"
#include <fstream>
#include <boost/algorithm/string.hpp>

namespace ara
{
namespace phm
{

bool LogicalSupervision::NextCheckpointReached(const SupervisionCheckpoint& checkpoint, const ProcessId pid)
{
    // check SupervisionCheckpoint to process Association
    //@uptrace{SWS_PHM_01229}
    if (!CheckProcessAssociation(checkpoint, pid)) {
        return false;
    }

    if (supervisionStatus_ == Status::INCORRECT) {
        return true;
    }

    bool relevant = true;
    CheckpointTransitionState state = GetCheckpointTransitionState(checkpoint);
    switch (state) {
    case CheckpointTransitionState::NOT_IN_GRAPH:  // @uptrace{ASWS_HM_00297,
                                                   // 3ae49083c76214a8507fcf601def22db9766c6e3}
        relevant = false;  // ignore
        break;
    case CheckpointTransitionState::INACTIVE_INITIAL:
        currentCheckpoint_ = checkpoint;
        supervisionActive_ = true;
        logger_.LogInfo() << "    Logical Supervision Graph: inactive initial";
        break;
    case CheckpointTransitionState::INACTIVE_INCORRECT:
        supervisionStatus_ = Status::INCORRECT;
        logger_.LogInfo() << "    Logical Supervision Graph: inactive incorrect";
        break;
    case CheckpointTransitionState::ACTIVE_INVALID:
        // supervisionActive_ = false;
        supervisionStatus_ = Status::INCORRECT;
        logger_.LogInfo() << "    Logical Supervision Graph: active invalid";
        break;
    case CheckpointTransitionState::ACTIVE_VALID:
        // remains active and correct
        currentCheckpoint_ = checkpoint;
        logger_.LogInfo() << "    Logical Supervision Graph: active valid";
        break;
    case CheckpointTransitionState::ACTIVE_FINAL:
        currentCheckpoint_ = checkpoint;
        supervisionActive_ = false;
        logger_.LogInfo() << "    Logical Supervision Graph: active final";
        break;
    default:
        // should never happen
        logger_.LogError() << "    Logical Supervision Graph: Unexpected state!";
        break;
    }
    return relevant;
}

bool LogicalSupervision::CheckProcessAssociation(const SupervisionCheckpoint& checkpoint, const ProcessId pid)
{
    // checkpoint has to be an initial checkpoint, final checkpoint or part of the transitions
    // additionally, the actual process name has to match the modeled process name

    auto initial_itr = initialCheckpoints_.find(checkpoint);
    if (initial_itr != initialCheckpoints_.end()) {
        return ProcessNameIsAsModeled(initial_itr->process_, pid);
    }

    auto final_itr = finalCheckpoints_.find(checkpoint);
    if (final_itr != finalCheckpoints_.end()) {
        return ProcessNameIsAsModeled(final_itr->process_, pid);
    }

    auto transition_itr = transitions_.find(checkpoint);
    if (transition_itr != transitions_.end()) {
        return ProcessNameIsAsModeled(transition_itr->first.process_, pid);
    }

    return false;
}

LogicalSupervision::CheckpointTransitionState LogicalSupervision::GetCheckpointTransitionState(
    const SupervisionCheckpoint& checkpoint)
{
    CheckpointTransitionState state = CheckpointTransitionState::NOT_IN_GRAPH;

    if (!supervisionActive_) {
        if (initialCheckpoints_.find(checkpoint) != initialCheckpoints_.end()) {
            state = CheckpointTransitionState::INACTIVE_INITIAL;  // correct
        } else if (transitions_.find(checkpoint) != transitions_.end()
            || finalCheckpoints_.find(checkpoint)
                != finalCheckpoints_.end()) {  // edge case: final checkpoint with no transition
            state = CheckpointTransitionState::INACTIVE_INCORRECT;  // incorrect
        } else {
            // not in graph -> ignore (ASWS_HM_00297)
        }
    } else {  // active
        auto range = transitions_.equal_range(checkpoint);
        for (auto i = range.first; i != range.second; ++i) {
            // at least one transition with this target checkpoint
            state = CheckpointTransitionState::ACTIVE_INVALID;  // assumption: invalid transition
            if (i->second == currentCheckpoint_) {
                state = CheckpointTransitionState::ACTIVE_VALID;  // correct, valid transition
                if (finalCheckpoints_.find(checkpoint) != finalCheckpoints_.end()) {
                    state = CheckpointTransitionState::ACTIVE_FINAL;  // final checkpoint, supervision end
                }
                break;
            }
        }
        // range empty? -> state is still NOT_IN_GRAPH
        if (CheckpointTransitionState::NOT_IN_GRAPH == state) {
            // empty -> no transition -> see if checkpoint is in graph anyway
            // 1) initial checkpoint?
            // 2) final checkpoint?
            if (initialCheckpoints_.find(checkpoint) != initialCheckpoints_.end()
                || finalCheckpoints_.find(checkpoint) != finalCheckpoints_.end()) {
                state = CheckpointTransitionState::ACTIVE_INVALID;  // in graph, but no transition
            } else {
                // no transition, not initial -> not in graph -> ignore (ASWS_HM_00297)
            }
        }
    }
    return state;
}
LogicalSupervision::LogicalSupervision(ara::log::Logger& logger,
    const ara::core::Vector<SupervisionCheckpoint>& initialCheckpoints,
    const ara::core::Vector<SupervisionCheckpoint>& finalCheckpoints,
    const ara::core::Vector<std::pair<SupervisionCheckpoint, SupervisionCheckpoint> >& transitions)
    : LocalSupervision(logger)
    , initialCheckpoints_(initialCheckpoints.begin(), initialCheckpoints.end())
    , finalCheckpoints_(finalCheckpoints.begin(), finalCheckpoints.end())
    , transitions_(transitions.begin(), transitions.end())
    , currentCheckpoint_{initialCheckpoints[0]}
{ }

LogicalSupervision::~LogicalSupervision()
{ }

}  // namespace phm
}  // namespace ara
