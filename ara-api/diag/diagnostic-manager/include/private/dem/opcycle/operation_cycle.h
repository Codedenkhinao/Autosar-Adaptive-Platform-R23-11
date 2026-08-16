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

#ifndef SOURCE_DEM_OPCYCLE_OPERATION_CYCLE_H_
#define SOURCE_DEM_OPCYCLE_OPERATION_CYCLE_H_

#include <memory>
#include <set>

#include "ara/diag/impl_type_operationcyclestatetype.h"
#include "dem/events/dem_event.h"
#include "dem/service_skeleton/operation_cycle_impl.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace opcycle
{

/**
 * \brief OperationCycle class
 * */
class OperationCycle
{
public:
    /**
     * \brief Constructor of OperationCycle.
     *
     * \param config The config object.
     */
    explicit OperationCycle(const boost::property_tree::ptree& config);
    ~OperationCycle() = default;

    typedef std::shared_ptr<OperationCycle> Ptr;
    typedef std::set<event::DemEvent::Ptr> EventSetType;

    /**
     * \brief SetOperationCycleState changes Operation Cycle state to new_state
     *
     * \param new_state New state for operation cycle.
     */
    void SetOperationCycleState(const ara::diag::OperationCycleStateType new_state);

    /**
     * \brief GetOperationCycleState returns the current Operation Cycle state
     */
    ara::diag::OperationCycleStateType GetOperationCycleState() const
    {
        return state_;
    }

    /**
     * \brief GetOperationcCycleInterface returns the ara::com interface OperationCycle
     */
    service::OperationCycleImpl& GetOperationCycleInterface()
    {
        return operation_cycle_;
    }

    void RegisterEvent(event::DemEvent::Ptr event);
    void RemoveEvent(event::DemEvent::Ptr event);
    const EventSetType& GetEventList() const;

private:
    /**
     * \brief Current state of the Operation Cycle.
     * */
    OperationCycleStateType state_ = OperationCycleStateType::kEnd;

    /**
     * \brief Set of registered events.
     * */
    EventSetType events_;

    /*
     * \brief The implementation of the IO services for event setting.
     * */
    service::OperationCycleImpl operation_cycle_;
};

} /* namespace opcycle */
} /* namespace dem */
} /* namespace diag */
} /* namespace ara */

#endif /* SOURCE_DEM_OPCYCLE_OPERATION_CYCLE_H_ */
