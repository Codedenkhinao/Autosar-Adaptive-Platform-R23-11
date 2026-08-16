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

#include "vehicle_driver_application_interface.h"

#include "calls.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
using namespace std::string_literals;

using VehicleDriverApplicationInterfaceSkeleton = ara::vucm::skeleton::VehicleDriverApplicationInterfaceSkeleton;

static ara::core::String newCallMarker = "new call";
static ara::core::String rejectCallMarker = "call is rejected, because service implementation is not available";

ara::core::Future<void> VehicleDriverApplicationInterface::AllowCampaign()
{
    log_.LogDebug() << ara::core::String(__func__) << newCallMarker;

    ara::core::Future<void>::PromiseType promise;
    return promise.get_future();
}

ara::core::Future<void> VehicleDriverApplicationInterface::CancelCampaign(const bool& disableCampaign)
{
    log_.LogDebug() << ara::core::String(__func__) << newCallMarker;

    static_cast<void>(disableCampaign);

    log_.LogDebug() << "received CancelCampaign(" << (disableCampaign ? "true" : "false") << ") from driver";
    ara::core::Future<void>::PromiseType promise;
    ara::core::Future<void> future = promise.get_future();

    impl_->CancelCampaign(std::move(promise), disableCampaign);

    return future;
}

ara::core::Future<void> VehicleDriverApplicationInterface::DriverApproval(const bool& approval)
{
    log_.LogDebug() << ara::core::String(__func__) << newCallMarker;

    if (!impl_) {  // nullptr protection
        log_.LogError() << ara::core::String(__func__) << rejectCallMarker;
        ara::core::Future<void>::PromiseType promise;
        promise.SetError(VUcmErrc::kOperationNotPermitted);
        return promise.get_future();
    }

    return impl_->DriverApproval(approval);
}

ara::core::Future<void> VehicleDriverApplicationInterface::ReportUnsupportedSafetyConditions(
    const VehicleConditionCollectionType& unsupportedSafetyConditions)
{
    if (!impl_) {
        log_.LogError() << ara::core::String(__func__) << rejectCallMarker;
        ara::core::Future<void>::PromiseType promise;
        promise.SetError(VUcmErrc::kOperationNotPermitted);
        return promise.get_future();
    }

    return impl_->ReportUnsupportedSafetyConditions(unsupportedSafetyConditions);
}

ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetCampaignHistoryOutput>
VehicleDriverApplicationInterface::GetCampaignHistory(const std::uint64_t& timestampGE,
    const std::uint64_t& timestampLT)
{
    log_.LogDebug() << ara::core::String(__func__) << newCallMarker;

    static_cast<void>(timestampGE);
    static_cast<void>(timestampLT);
    ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetCampaignHistoryOutput>::PromiseType promise;
    return promise.get_future();
}

ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetSwClusterInfoOutput>
VehicleDriverApplicationInterface::GetSwClusterInfo()
{
    log_.LogDebug() << ara::core::String(__func__) << newCallMarker;

    if (!impl_) {  // nullptr protection
        log_.LogError() << ara::core::String(__func__) << rejectCallMarker;
        ara::core::Promise<GetSwClusterInfoOutput> promise;
        promise.SetError(VUcmErrc::kOperationNotPermitted);
        return promise.get_future();
    }

    return impl_->GetSwClusterInfo();
}

ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetSwPackageDescriptionOutput>
VehicleDriverApplicationInterface::GetSwPackageDescription()
{
    log_.LogDebug() << ara::core::String(__func__) << newCallMarker;

    if (!impl_) {  // nullptr protection
        log_.LogError() << ara::core::String(__func__) << rejectCallMarker;
        ara::core::Promise<GetSwPackageDescriptionOutput> promise;
        promise.SetError(VUcmErrc::kOperationNotPermitted);
        return promise.get_future();
    }

    return impl_->GetSwPackageDescription();
}

ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetSwProcessProgressOutput>
VehicleDriverApplicationInterface::GetSwProcessProgress()
{
    ara::core::Promise<GetSwProcessProgressOutput> promise;
    auto future = promise.get_future();

    if (!impl_) {  // nullptr protection

        // this situation is not specified; just reject the client call and hope it eventually gets better
        log_.LogError() << ara::core::String(__func__) << rejectCallMarker;
        promise.SetError(VUcmErrc::kOperationNotPermitted);

    } else {

        CallId callId = calls::vda::GetSwProcessProgress::registerPromise(std::move(promise), "GetSwProcessProgress");
        log_.LogDebug() << calls::getText(callId) << newCallMarker;

        impl_->GetSwProcessProgress(callId);
    }

    return future;
}

ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetSwTransferToUCMMasterProgressOutput>
VehicleDriverApplicationInterface::GetSwTransferToUCMMasterProgress()
{
    ara::core::Promise<GetSwTransferToUCMMasterProgressOutput> promise;
    auto future = promise.get_future();

    if (!impl_) {  // nullptr protection

        // this situation is not specified; just reject the client call and hope it eventually gets better
        log_.LogError() << ara::core::String(__func__) << rejectCallMarker;
        promise.SetError(VUcmErrc::kOperationNotPermitted);

    } else {

        CallId callId
            = calls::vda::GetSwTransferToUCMMasterProgress::registerPromise(std::move(promise), "GetSwProcessProgress");
        log_.LogDebug() << calls::getText(callId) << newCallMarker;

        impl_->GetSwTransferToUCMMasterProgress(callId);
    }

    return future;
}

ara::core::Future<VehicleDriverApplicationInterfaceSkeleton::GetSwTransferToUCMProgressOutput>
VehicleDriverApplicationInterface::GetSwTransferToUCMProgress()
{
    ara::core::Promise<GetSwTransferToUCMProgressOutput> promise;
    auto future = promise.get_future();
    // TODO: Implement
    return future;
}

void VehicleDriverApplicationInterface::SetImplementation(VehiclePackageManagerImpl* implementation)
{
    log_.LogDebug() << "connected to implementation @" << std::hex << static_cast<void*>(implementation);
    impl_ = implementation;
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
