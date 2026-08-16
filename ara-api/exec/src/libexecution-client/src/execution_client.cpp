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

#include "ara/exec/execution_client.h"
#include "ara/exec/exec_error_domain.h"
#include "ara/exec/internal/pipe_write_end.h"
#include "ara/exec/internal/pipe_read_end.h"
#include "ara/exec/internal/constant.h"
#include "ara/exec/internal/serialization.h"

#include "ara/log/logger.h"

#include <unistd.h>
#include <chrono>
#include <thread>

namespace ara
{
namespace exec
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("EXCL", "Execution Client implementation", ara::log::LogLevel::kInfo);
    return logger;
}
}  // namespace

ExecutionClient::ExecutionClient() noexcept
{ }

ExecutionClient::~ExecutionClient() noexcept
{ }

ara::core::Result<void> ExecutionClient::ReportExecutionState(ExecutionState state) const noexcept
{
    try {
        ara::exec::internal::PipeInput execStatePipeInput(ara::exec::internal::kExecutionClientWriteFd);
        ara::exec::internal::PipeOutput execStatePipeOutput(ara::exec::internal::kExecutionClientReadFd);

        execStatePipeInput.Write(
            ara::exec::internal::ExecutionClientOperation::kReportExecutionState, sizeof(state), &state);

        ara::core::String packedResponse;
        ExecutionStateResponseStatus responseStatus;

        constexpr static std::chrono::milliseconds sleepTime(25);
        constexpr static unsigned int maxNumberOfAttempts = 20;
        unsigned int numberOfAttempts = 0;

        std::this_thread::sleep_for(sleepTime);

        while (numberOfAttempts < maxNumberOfAttempts) {

            std::unique_ptr<internal::PipeMessage> message = execStatePipeOutput.Read();

            if (message == nullptr) {
                ++numberOfAttempts;
                std::this_thread::sleep_for(sleepTime);
                continue;
            }

            if (message.get()->header.tag != internal::ExecutionClientOperation::kReportExecutionStateReponse) {
                GetLogger().LogError() << "Unexpected response after ReportExecutionState with tag:"
                                       << message.get()->header.tag;
                return ara::core::Result<void>::FromError(ara::exec::MakeErrorCode(
                    ara::exec::ExecErrc::kGeneralError, ara::core::ErrorDomain::SupportDataType{0}));
            }

            packedResponse.reserve(message.get()->header.length);
            packedResponse.insert(packedResponse.begin(), message.get()->data.cbegin(), message.get()->data.cend());

            internal::UnpackExecutionStateReportResponse(packedResponse, responseStatus);

            if (responseStatus == ExecutionStateResponseStatus::kSuccess) {
                GetLogger().LogInfo() << "Received confirmation of Execution State Running report.";
                return ara::core::Result<void>::FromValue();
            } else if (responseStatus == ExecutionStateResponseStatus::kInvalidTransition
                || responseStatus == ExecutionStateResponseStatus::kInvalidReport) {
                GetLogger().LogError() << "Execution state report was rejected as the report was invalid or wrong.";
                return ara::core::Result<void>::FromError(ara::exec::MakeErrorCode(
                    ara::exec::ExecErrc::kInvalidTransition, ara::core::ErrorDomain::SupportDataType{0}));
            } else if (responseStatus == ExecutionStateResponseStatus::kReportNotAllowed) {
                /// @uptrace{SWS_EM_01403, f090dedd16ca914054f52f86374e67ab5d73c083}
                ara::core::Abort("ExecutionClient::ReportExecutionState invoked by non-reporting Process.");
            }
        }

        GetLogger().LogInfo() << "Encountered timeout for response after Execution State report.";
        return ara::core::Result<void>::FromValue();
    } catch (const std::exception& ex) {
        GetLogger().LogError() << "Caught exception during ReportExecutionState() with message:" << ex.what();

        return ara::core::Result<void>::FromError(ara::exec::MakeErrorCode(
            ara::exec::ExecErrc::kCommunicationError, ara::core::ErrorDomain::SupportDataType{0}));
    } catch (...) {
        GetLogger().LogError() << "Unknown error occured during ReportExecutionState().";

        return ara::core::Result<void>::FromError(
            ara::exec::MakeErrorCode(ara::exec::ExecErrc::kGeneralError, ara::core::ErrorDomain::SupportDataType{0}));
    }
}

}  // namespace exec
}  // namespace ara
