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

#include "error_handler.h"
#include "constants.h"
#include "ara/log/logger.h"
//#include "ara/phm/handler.h"
#include <chrono>
#include <thread>

namespace
{
ara::log::Logger& GetLogger() noexcept
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("SMEH", "State Manager Error Handler");
    return logger;
}

static constexpr auto recoveryFifo = "/usr/run/ara-phm/recovery-fifo";
//static ara::phm::Handler gRecovery{};
}  // namespace

//void ara::phm::Handler::RecoveryHandler()
//{
    //gRecovery.StopOffer();
    // TODO: Once the argument executionErrorEvent in RecoveryHandler() was added by PHM, get the FunctionGroup and set
    // it to Off or a safe state.
    //GetLogger().LogInfo() << "Got information from PHM that MonitoredApplication has crashed.";
    //gRecovery.Offer();
//}

namespace apd
{
namespace sm
{

ErrorHandler::ErrorHandler(std::shared_ptr<StateRequestBuffer> stateRequestBuffer)
    : //pipeObjectSafetyClient_(recoveryFifo)
    stateRequestBuffer_(stateRequestBuffer)
    , undefinedFGStateStrategy_(std::make_unique<APDUndefinedFGStateStrategy>())
{
    // Register Callback function for MonitoredApplication (from PHM)
    //gRecovery.RegisterHandler("RecoveryHandler");
    //gRecovery.Offer();
}

ErrorHandler::~ErrorHandler()
{
    if (isProcessingRecoveryRequest_) {
        isProcessingRecoveryRequest_ = false;
        if (processRecoveryRequestThread_.joinable()) {
            processRecoveryRequestThread_.join();
        }
        // Recovery Handler is no longer available, so stop offer the service.
        //gRecovery.StopOffer();
    } else {
        // Do nothing
    }
}

void ErrorHandler::HandleUndefinedFunctionGroupState(ara::core::StringView functionGroupName)
{
    undefinedFGStateStrategy_->Act(functionGroupName, stateRequestBuffer_);
}

void ErrorHandler::ProcessRecoveryRequestFunc()
{
    const std::size_t kHandlerLength = sizeof(kHandlerCall);
    char gRead[kHandlerLength];
    //pipeObjectSafetyClient_.NamedPipeOpen(recoveryFifo, ara::phm::internal::NamedPipe::Direction::READ);
    while (isProcessingRecoveryRequest_) {
        // Notification data sent from PHM Daemon when supervision fails
        //pipeObjectSafetyClient_.NamedPipeRead(gRead, sizeof(gRead));
        //if (strcmp(gRead, kHandlerCall) == 0) {
        //    // Send acknowledgement to PHM that recovery request is being processed
        //    gRecovery.SendMessageToPhm("kSuccess");
        //    gRecovery.RecoveryHandler();
        //}
        std::this_thread::sleep_for(kSleepTime);
    }
}

void ErrorHandler::CheckForRecoveryActions()
{
    if (!isProcessingRecoveryRequest_) {
        isProcessingRecoveryRequest_ = true;
        // Reading from pipe will block other activities. Hence, launch new thread for this process function.
        processRecoveryRequestThread_ = std::thread{&ErrorHandler::ProcessRecoveryRequestFunc, this};
    } else {
        // Thread has already been created, do nothing.
    }
}
}  // namespace sm
}  // namespace apd
