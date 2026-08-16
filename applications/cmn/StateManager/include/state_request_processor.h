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

#ifndef APD_SM_STATE_REQUEST_PROCESSOR_H
#define APD_SM_STATE_REQUEST_PROCESSOR_H

#include "em_facade.h"
#include "state_request_buffer.h"
#include "groups_and_states.h"
#include "apd/strategies/apd_request_strategy.h"
#include "apd/strategies/apd_request_result_strategy.h"
#include "apd/strategies/apd_shutdown_strategy.h"
#include "update_handler.h"
#include <mutex>

namespace apd
{
namespace sm
{

class UpdateHandler;

class StateRequestProcessor final
{
public:
    StateRequestProcessor(EmFacade& emFacade,
        std::shared_ptr<StateRequestBuffer> stateRequestBuffer,
        std::shared_ptr<UpdateHandler> updateHandler,
        ara::core::Vector<internal::GroupsAndStates>& listOfGroupsAndStates);

    void ProcessStateRequest();

    /// @brief Stops to process state requests in the buffer. Blocks until ongoing state requests finished.
    void StopProcessingStateRequests() noexcept;
    void RestartProcessingStateRequests() noexcept;

private:
    /// @brief Decides if the given state request should be declined.
    /// @returns true if the state request should be declined.
    bool IsRequestDeclined(std::shared_ptr<StateRequest> stateRequest) noexcept;

    EmFacade& emFacade_;
    std::unique_ptr<ShutdownStrategy> shutdownStrategy_;
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer_;
    std::shared_ptr<UpdateHandler> updateHandler_;
    ara::core::Vector<apd::sm::internal::GroupsAndStates>& listOfGroupsAndStates_;
    std::unique_ptr<RequestResultStrategy> requestResultStrategy_;
    std::unique_ptr<RequestStrategy> requestStrategy_;

    bool processStateRequests_;
    std::mutex processStateRequestsMutex_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_STATE_REQUEST_PROCESSOR_H_
