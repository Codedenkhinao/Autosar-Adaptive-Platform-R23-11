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

#ifndef APD_SM_ERROR_HANDLER_H_
#define APD_SM_ERROR_HANDLER_H_

#include "state_request_buffer.h"
#include "apd/strategies/apd_undefined_fg_state_strategy.h"
#include "ara/exec/state_client.h"
//#include "ara/phm/named_pipe.h"
#include <memory>
#include <atomic>
#include <thread>

namespace apd
{
namespace sm
{

class ErrorHandler final
{
public:
    ErrorHandler(std::shared_ptr<StateRequestBuffer> stateRequestBuffer);
    ErrorHandler(const ErrorHandler&) = delete;
    ErrorHandler& operator=(const ErrorHandler&) = delete;
    ErrorHandler(ErrorHandler&&) = delete;
    ErrorHandler& operator=(ErrorHandler&&) = delete;
    ~ErrorHandler();

    /// @brief Tries to set the affected FunctionGroup to a defined state again.
    /// @param[in] functionGroupName the identifier of the FunctionGroup.
    void HandleUndefinedFunctionGroupState(ara::core::StringView functionGroupName);
    /// @brief Handle recovery request from PHM in seperated thread.
    void CheckForRecoveryActions();

private:
    //ara::phm::internal::NamedPipe pipeObjectSafetyClient_;
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer_;
    std::thread processRecoveryRequestThread_;
    std::atomic_bool isProcessingRecoveryRequest_ = {false};
    /// @brief Checks if PHM noticed an error in one of the supervised applications.
    void ProcessRecoveryRequestFunc();
    std::unique_ptr<UndefinedFGStateStrategy> undefinedFGStateStrategy_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_ERROR_HANDLER_H_
