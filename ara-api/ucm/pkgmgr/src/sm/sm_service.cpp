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

#include "sm/sm_service.h"

// generated
#include "error_domain_ucm.h"  // UcmErrc

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

// helpers
static ara::core::Future<void> FulfilledFutureWithPrepareUpdateFailed()
{
    ara::core::Promise<void> promise;
    promise.SetError(UcmErrc::kPrepareUpdateFailed);
    return promise.get_future();
}

static ara::core::String join(ara::core::Vector<ara::core::String> const& strings, const char c)
{
    ara::core::String result;

    for (auto it = strings.begin(); it != strings.end(); ++it) {
        if (it != strings.begin()) {
            result += c;
        }
        result += *it;
    }
    return result;
}

UpdateRequestService::UpdateRequestService() noexcept
    : service_(nullptr)
{ }

bool UpdateRequestService::Init() noexcept
{
    if (service_) {
        return true;
    } else {
        const auto foundService = GetConfiguredUpdateRequestService();
        if (foundService) {
            service_ = *foundService;
            log_.LogInfo() << "SM initialization succeeded";
            return true;
        }
    }
    log_.LogError() << "SM initialization failed, because no SM service is found yet";
    return false;
}

ara::core::Future<void> UpdateRequestService::StartUpdateSession() noexcept
{
    log_.LogDebug() << ara::core::String("SM->") + __func__ << "is requested";
    if (Init()) {
        return service_->RequestUpdateSession();
    } else {
        log_.LogWarn() << __func__ << "failed, because SM service is not available";
        return FulfilledFutureWithPrepareUpdateFailed();
    }
}
void UpdateRequestService::StopUpdateSession() noexcept
{
    log_.LogDebug() << ara::core::String("SM->") + __func__ << "is requested";
    if (Init())
        service_->StopUpdateSession();
}
ara::core::Future<void> UpdateRequestService::ResetMachine() noexcept
{
    log_.LogDebug() << ara::core::String("SM->") + __func__ << "is requested";
    if (Init()) {
        return service_->ResetMachine();
    } else {
        log_.LogWarn() << __func__ << "failed, because SM service is not available";
        return FulfilledFutureWithPrepareUpdateFailed();
    }
}
ara::core::Future<void> UpdateRequestService::PrepareUpdate(
    const ara::core::Vector<ara::core::String>& FunctionGroupList) noexcept
{
    log_.LogDebug() << ara::core::String("SM->") + __func__ + "(" + join(FunctionGroupList, ',') + ")"
                    << "is requested";
    if (Init()) {
        return service_->PrepareUpdate(FunctionGroupList);
    } else {
        log_.LogWarn() << __func__ << "failed, because SM service is not available";
        return FulfilledFutureWithPrepareUpdateFailed();
    }
}
ara::core::Future<void> UpdateRequestService::VerifyUpdate(
    const ara::core::Vector<ara::core::String>& FunctionGroupList) noexcept
{
    log_.LogDebug() << ara::core::String("SM->") + __func__ + "(" + join(FunctionGroupList, ',') + ")"
                    << "is requested";
    if (Init()) {
        return service_->VerifyUpdate(FunctionGroupList);
    } else {
        log_.LogWarn() << __func__ << "failed, because SM service is not available";
        return FulfilledFutureWithPrepareUpdateFailed();
    }
}
ara::core::Future<void> UpdateRequestService::PrepareRollback(
    const ara::core::Vector<ara::core::String>& FunctionGroupList) noexcept
{
    log_.LogDebug() << ara::core::String("SM->") + __func__ + "(" + join(FunctionGroupList, ',') + ")"
                    << "is requested";
    if (Init()) {
        return service_->PrepareRollback(FunctionGroupList);
    } else {
        log_.LogWarn() << __func__ << "failed, because SM service is not available";
        return FulfilledFutureWithPrepareUpdateFailed();
    }
}

ara::core::Optional<ServiceProxyPtr> UpdateRequestService::GetConfiguredUpdateRequestService() const noexcept
{
    const auto findservice_result = UpdateRequestProxy::FindService(
        ara::core::InstanceSpecifier("package_manager/package_manager_root/UpdateRequestRPort"));

    if (!findservice_result.HasValue()) {
        log_.LogError() << __func__ << "failed, because no SM service is available:" << findservice_result.Error();
        return {};
    }

    const ara::com::ServiceHandleContainer<UpdateRequestProxy::HandleType> foundHandles = findservice_result.Value();

    if (!foundHandles.empty()) {
        log_.LogInfo() << __func__ << "found SM service instance";
        return std::make_shared<UpdateRequestProxy>(foundHandles[0]);
    } else {
        log_.LogError() << __func__ << "failed, because no SM service instances are available";
        return {};
    }
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
