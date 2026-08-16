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

#ifndef APD_SM_STATE_REQUEST_BUFFER_H
#define APD_SM_STATE_REQUEST_BUFFER_H

#include "ara/core/optional.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"

#include <cstdint>
#include <mutex>
#include <atomic>

namespace apd
{
namespace sm
{

enum class StateRequestStatus
{
    kWaiting,
    kPerformed,
    kDeclined,
    kFailed
};

struct StateRequest
{
    StateRequest(const ara::core::String& group, const ara::core::String& state)
        : functionGroup(group)
        , newState(state)
        , requestedByTriggerInOut(false)
        , maxNumberOfAttempts(0)
        , finished(false)
        , status(StateRequestStatus::kWaiting)
    { }

    /// @brief The affected FunctionGroup of the request.
    ara::core::String functionGroup;
    /// @brief The new requested FunctionGroupState.
    ara::core::String newState;
    /// @brief A flag that indicates if the request was requested by the TriggerInOut service.
    bool requestedByTriggerInOut;
    /// @brief The number of retry attempts in case the request is declined by EM.
    int maxNumberOfAttempts;
    /// @brief A flag that indicates if the request is finished (by SM or EM).
    std::atomic<bool> finished;
    /// @brief The current status of the request. Becomes final with the finished flag.
    StateRequestStatus status;
};

struct PriorityStateRequest
{
    std::shared_ptr<StateRequest> stateRequest;
    std::uint8_t priority;
};

class StateRequestBuffer final
{
public:
    StateRequestBuffer();

    /// @brief Inserts a StateRequest without priority in the buffer.
    void Insert(std::shared_ptr<StateRequest> stateRequest);

    /// @brief Inserts a StateRequest with priority in the buffer. Low values are given the highest priority.
    void Insert(std::shared_ptr<StateRequest> priorityStateRequest, std::uint8_t prio);

    /// @brief Returns the StateRequest with the lowest prio in the buffer. Longer waiting requests are preferred if no
    /// prio is given. No value is returned if there are no StateRequests in the buffer.
    std::shared_ptr<StateRequest> Extract();

private:
    /// @brief Removes a StateRequest from the buffer with priorities.
    std::shared_ptr<StateRequest> ExtractPriorities();
    /// @brief Removes a StateRequest from the buffer without priorities.
    std::shared_ptr<StateRequest> ExtractDefault();

    ara::core::Vector<std::shared_ptr<StateRequest>> stateRequests_;
    ara::core::Vector<PriorityStateRequest> priorityStateRequests_;
    mutable std::mutex stateRequestsMutex_;
    mutable std::mutex priorityStateRequestsMutex_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_STATE_REQUEST_BUFFER_H_
