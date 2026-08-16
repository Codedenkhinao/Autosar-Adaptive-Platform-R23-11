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

#include "state_request_buffer.h"
#include <algorithm>

namespace apd
{
namespace sm
{

StateRequestBuffer::StateRequestBuffer()
{ }

void StateRequestBuffer::Insert(std::shared_ptr<StateRequest> stateRequest)
{
    stateRequest->status = StateRequestStatus::kWaiting;
    stateRequest->finished = false;

    std::lock_guard<std::mutex> guard(stateRequestsMutex_);
    stateRequests_.insert(stateRequests_.begin(), stateRequest);
}

void StateRequestBuffer::Insert(std::shared_ptr<StateRequest> priorityStateRequest, std::uint8_t prio)
{
    priorityStateRequest->status = StateRequestStatus::kWaiting;
    priorityStateRequest->finished = false;

    std::lock_guard<std::mutex> guard(priorityStateRequestsMutex_);
    priorityStateRequests_.insert(priorityStateRequests_.begin(), PriorityStateRequest{priorityStateRequest, prio});
}

std::shared_ptr<StateRequest> StateRequestBuffer::Extract()
{
    std::shared_ptr<StateRequest> request = ExtractPriorities();

    if (request == nullptr) {
        request = ExtractDefault();
    }

    return request;
}

std::shared_ptr<StateRequest> StateRequestBuffer::ExtractPriorities()
{
    std::lock_guard<std::mutex> guard(priorityStateRequestsMutex_);

    auto it = std::min_element(priorityStateRequests_.begin(),
        priorityStateRequests_.end(),
        [](const PriorityStateRequest& lhs, const PriorityStateRequest& rhs) { return lhs.priority > rhs.priority; });

    if (it == priorityStateRequests_.end()) {
        return {};
    }

    std::shared_ptr<StateRequest> ret = it->stateRequest;
    priorityStateRequests_.erase(it);

    return ret;
}

std::shared_ptr<StateRequest> StateRequestBuffer::ExtractDefault()
{
    std::lock_guard<std::mutex> guard(stateRequestsMutex_);
    if (stateRequests_.size() == 0) {
        return nullptr;
    }

    std::shared_ptr<StateRequest> res = stateRequests_.back();
    stateRequests_.pop_back();

    return res;
}

}  // namespace sm

}  // namespace apd
