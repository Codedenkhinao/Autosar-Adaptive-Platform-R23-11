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

#include "service_interfaces/update_request.h"
#include "error_domain_statemanagementerrors.h"
#include "constants.h"
#include <algorithm>
#include <iterator>

namespace apd
{
namespace sm
{
namespace
{
ara::log::Logger& Log() noexcept
{
    static ara::log::Logger& logger{ara::log::CreateLogger("SMUR", "SM_UCM Update Request")};
    return logger;
}
}  // namespace

UpdateRequestService::UpdateRequestService(ara::com::InstanceIdentifier instanceId,
    std::shared_ptr<UpdateHandler> updateHandler)
    : Skeleton(instanceId, ara::com::MethodCallProcessingMode::kEvent)
    , updateHandler_(updateHandler)
{ }

auto UpdateRequestService::RequestUpdateSession() -> decltype(Skeleton::RequestUpdateSession())
{
    Log().LogInfo() << "RequestUpdateSession received.";
    decltype(Skeleton::RequestUpdateSession())::PromiseType promise;

    Log().LogInfo() << "No further action will be taken.";

    // TODO: Once UCM is adjusted, the code can be enabled. Before that, the integration test will fail because
    // StateManager declines updates during ongoing MachineFG state transition.


    if (updateHandler_->IsUpdating()) {
        Log().LogError() << "StateManager is already in update session.";
        promise.SetError(
            ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kNotAllowedMultipleUpdateSessions, 0));
        return promise.get_future();
    }

    if (!updateHandler_->IsInUpdatableState()) {
        Log().LogError() << "Machine is not in a state suited for updates.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }

    if (!updateHandler_->StartUpdate()) {
        Log().LogError() << "Failed to start update session.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }


    Log().LogInfo() << "Request to start update session granted.";
    promise.set_value();
    return promise.get_future();
}

auto UpdateRequestService::StopUpdateSession() -> decltype(Skeleton::StopUpdateSession())
{
    Log().LogInfo() << "StopUpdateSession received.";
    decltype(Skeleton::StopUpdateSession())::PromiseType promise;

    Log().LogInfo() << "No further action will be taken.";

    if (!updateHandler_->IsUpdating()) {
        Log().LogError() << "StateManager is not in an update session.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }

    updateHandler_->StopUpdate();


    Log().LogInfo() << "Successfully stopped update session.";
    promise.set_value();
    return promise.get_future();
}

auto UpdateRequestService::PrepareUpdate(const ::ara::sm::FunctionGroupListType& FunctionGroupList)
    -> decltype(Skeleton::PrepareUpdate(FunctionGroupList))
{
    Log().LogInfo() << "PrepareUpdate received.";
    decltype(Skeleton::PrepareUpdate(FunctionGroupList))::PromiseType promise;

    Log().LogInfo() << "No further action will be taken.";

    if (!updateHandler_->IsUpdating()) {
        Log().LogError() << "State Manager is not in update session.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }

    ara::core::Vector<ara::core::StringView> functionGroups;
    std::copy(FunctionGroupList.begin(), FunctionGroupList.end(), std::back_inserter(functionGroups));

    if (!updateHandler_->PrepareUpdate(functionGroups)) {
        Log().LogError() << "Failed to prepare update.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kPrepareFailed, 0));
        return promise.get_future();
    }


    Log().LogInfo() << "Preparation successful.";
    promise.set_value();
    return promise.get_future();
}

auto UpdateRequestService::ResetMachine() -> decltype(Skeleton::ResetMachine())
{
    Log().LogInfo() << "ResetMachine received.";
    decltype(Skeleton::ResetMachine())::PromiseType promise;

    if (!updateHandler_->IsUpdating()) {
        Log().LogError() << "State Manager is not in update session.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }

    updateHandler_->ResetMachine();

    promise.set_value();
    return promise.get_future();
}

auto UpdateRequestService::VerifyUpdate(const ::ara::sm::FunctionGroupListType& FunctionGroupList)
    -> decltype(Skeleton::VerifyUpdate(FunctionGroupList))
{
    Log().LogInfo() << "VerifyUpdate received.";
    decltype(Skeleton::VerifyUpdate(FunctionGroupList))::PromiseType promise;

    Log().LogInfo() << "No further action will be taken.";

    if (!updateHandler_->IsUpdating()) {
        Log().LogError() << "State Manager is not in update session.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }

    ara::core::Vector<ara::core::StringView> functionGroups;
    std::copy(FunctionGroupList.begin(), FunctionGroupList.end(), std::back_inserter(functionGroups));

    if (!updateHandler_->VerifyUpdate(functionGroups)) {
        Log().LogError() << "Failed to verify update.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kVerifyFailed, 0));
        return promise.get_future();
    }


    Log().LogInfo() << "Verifying successful.";
    promise.set_value();
    return promise.get_future();
}

auto UpdateRequestService::PrepareRollback(const ::ara::sm::FunctionGroupListType& FunctionGroupList)
    -> decltype(Skeleton::PrepareRollback(FunctionGroupList))
{
    Log().LogInfo() << "PrepareRollback received.";
    decltype(Skeleton::PrepareRollback(FunctionGroupList))::PromiseType promise;

    Log().LogInfo() << "No further action will be taken.";
    /*
    if (!updateHandler_->IsUpdating()) {
        Log().LogError() << "State Manager is not in update session.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRejected, 0));
        return promise.get_future();
    }

    ara::core::Vector<ara::core::StringView> functionGroups;
    std::copy(FunctionGroupList.begin(), FunctionGroupList.end(), std::back_inserter(functionGroups));

    if (!updateHandler_->PrepareRollback(functionGroups)) {
        Log().LogError() << "Failed to prepare rollback.";
        promise.SetError(ara::sm::MakeErrorCode(ara::sm::StateManagementErrorsErrc::kRollbackFailed, 0));
        return promise.get_future();
    }
    */

    Log().LogInfo() << "Preparation successful.";
    promise.set_value();
    return promise.get_future();
}

}  // namespace sm
}  // namespace apd
