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

#include "dem/opcycle/operation_cycle.h"
using ara::diag::OperationCycleStateType;

#include "boost/property_tree/ptree.hpp"

namespace ara
{
namespace diag
{
namespace dem
{
namespace opcycle
{

OperationCycle::OperationCycle(const boost::property_tree::ptree& config)
    : operation_cycle_((ara::com::InstanceIdentifier(
                           ("SOME/IP:" + std::to_string(config.get<std::uint32_t>("cmwOpCycleSvcInstId"))).c_str())),
        this)
{ }

void OperationCycle::SetOperationCycleState(const OperationCycleStateType new_state)
{
    for (event::DemEvent::Ptr ev : events_) {
        ev->ReportOperationCycleStateTransition(new_state);
    }

    state_ = new_state;
    // report state to interface
    operation_cycle_.Notify(state_);
}

void OperationCycle::RegisterEvent(event::DemEvent::Ptr event)
{
    events_.insert(event);
}

void OperationCycle::RemoveEvent(event::DemEvent::Ptr event)
{
    events_.erase(event);
}

const OperationCycle::EventSetType& OperationCycle::GetEventList() const
{
    return events_;
}

} /* namespace opcycle */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */
