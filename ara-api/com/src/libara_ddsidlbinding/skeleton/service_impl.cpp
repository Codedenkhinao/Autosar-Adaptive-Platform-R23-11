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

#include "ara/com/illegal_state_exception.h"

#include "ara/com/internal/dds_idl/skeleton/service_impl.h"

using ara::com::InstanceIdentifier;

namespace
{

// Amount of threads handling method calls wihtin one service instance
constexpr uint32_t g_workerThreadAmount = 5u;

using ara::com::internal::dds::common::ExtendedServiceInfo;

ara::core::String AppendServiceToUserData(ara::core::StringView userData, ExtendedServiceInfo info)
{
    ara::core::String newUserData;

    if (userData.empty()) {
        newUserData = ::ara::com::internal::dds::common::PREFIX;
    } else {
        newUserData = userData;
        newUserData += '&';
    }

    return newUserData + makeServiceString(info);
}

ara::core::String RemoveServiceFromUserData(ara::core::StringView userData, ExtendedServiceInfo info)
{
    ara::core::String newUserData(userData);
    ara::core::String const service = ::ara::com::internal::dds::common::makeServiceString(info);

    size_t pos = newUserData.find("&" + service);
    if (pos != ara::core::String::npos) {
        newUserData.erase(pos, service.size() + 1);
    }

    pos = newUserData.find(service + "&");
    if (pos != ara::core::String::npos) {
        newUserData.erase(pos, service.size() + 1);
    }

    pos = newUserData.find(service);
    if (pos != ara::core::String::npos) {
        newUserData.erase(pos, service.size());
    }

    return newUserData;
}

}  // namespace

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
namespace skeleton
{

ServiceImpl::ServiceImpl(::ara::com::internal::skeleton::ServiceBase& service,
    types::ServiceId const& serviceId,
    InstanceIdentifier const& instanceId,
    common::HandleInfo handle)
    : ::ara::com::internal::skeleton::ServiceImplBase(instanceId)
    , service_(service)
    , serviceInfo_{serviceId, instanceId, 1, 1}
    , offered_(false)
    , handle_(handle)
    , requestsMutex_()
    , requestProcessingMode_(MethodCallProcessingMode::kPoll)
    , threadLock_()
    , shutdownWorker_(false)
    , startProcessing_(false)
    , cond_()
{ }

ServiceImpl::~ServiceImpl()
{
    if (IsOffered()) {
        StopOfferService();
    }
}

void ServiceImpl::OfferService(const types::ServiceId serviceId,
    const InstanceIdentifier& instanceIdentifier,
    const ::ara::com::internal::dds::types::ServiceVersionMajor majorServiceVersion,
    const ::ara::com::internal::dds::types::ServiceVersionMinor minorServiceVersion)
{
    if (IsOffered()) {
        return;
    }

    serviceInfo_ = common::ExtendedServiceInfo{serviceId, instanceIdentifier, majorServiceVersion, minorServiceVersion};

    auto participant = handle_.participant;
    auto oldUserData = participant->GetUserData();
    auto newUserData = AppendServiceToUserData(oldUserData, serviceInfo_);
    participant->SetUserData(newUserData);
    offered_ = true;
}

void ServiceImpl::StopOfferService()
{
    if (!IsOffered()) {
        return;
    }

    pendingRequests_.clear_queue();

    auto userData = RemoveServiceFromUserData(handle_.participant->GetUserData(), serviceInfo_);
    handle_.participant->SetUserData(userData);
    offered_ = false;
}

void ServiceImpl::OfferEvent(EventImplBase& event)
{
    if (IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::OfferEvent(): event should be offered before offering service";
        return;
    }

    if (event.IsOffered()) {
        common::logger().LogError() << "skeleton::ServiceImpl::OfferEvent(): event was already offered";
        return;
    }

    auto offerRes = event.Offer(handle_);
    if (!offerRes) {
        common::logger().LogError() << "skeleton::ServiceImpl::OfferEvent(): event offering failed";
    }
}

void ServiceImpl::StopOfferEvent(EventImplBase& event)
{
    if (IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::StopOfferEvent(): cannot stop offering event because service is still offered";
        return;
    }

    if (event.IsOffered()) {
        event.StopOffer();
    }
}

void ServiceImpl::OfferMethod(MethodImplBase& method)
{
    if (IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::OfferMethod(): method should be offered before offering service";
        return;
    }

    if (method.IsOffered()) {
        common::logger().LogError() << "skeleton::ServiceImpl::OfferMethod(): method was already offered";
        return;
    }

    method.Offer(handle_, [this](MethodImplBase* methodRef, typename MethodImplBase::requestId_t requestId) {
        Execute(methodRef, requestId);
    });
    methods_.push_back(&method);
}

void ServiceImpl::StopOfferMethod(MethodImplBase& method)
{
    if (IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::StopOfferMethod(): cannot stop offering method because service is still offered";
        return;
    }

    if (method.IsOffered()) {
        method.StopOffer();
        methods_.erase(std::remove(methods_.begin(), methods_.end(), &method), methods_.end());
    }
}

void ServiceImpl::OfferField(FieldImplBase& field)
{
    if (IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::OfferField(): field should be offered before offering service";
        return;
    }

    if (field.IsOffered()) {
        common::logger().LogError() << "skeleton::ServiceImpl::OfferField(): field was already offered";
        return;
    }

    field.Offer(this);
}

void ServiceImpl::StopOfferField(FieldImplBase& field)
{
    if (IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::StopOfferField(): cannot stop offering field because service is still offered";
        return;
    }

    if (!field.IsOffered()) {
        common::logger().LogError()
            << "skeleton::ServiceImpl::OfferField(): cannot stop offering field because field was already not offered";
        return;
    }

    field.StopOffer(this);
}

/// @uptrace{SWS_CM_11155, be14ecfe7f647ac808d8b5ca788bd7f0f9dc9c3d}
ara::core::Future<bool> ServiceImpl::ProcessNextMethodCall()
{
    std::lock_guard<std::mutex> guard(requestsMutex_);
    if (requestProcessingMode_ != MethodCallProcessingMode::kPoll) {
        throw IllegalStateException("ProcessNextMethodCall() called in non-polling mode!");
    }

    if (pendingRequests_.get_size() == 0) {
        CollectPendingRequests();
    }

    request_t request;
    ara::core::Promise<bool> promise;
    if (pendingRequests_.try_pop(request)) {
        promise.set_value(request.second->ProcessRequest(request.first));
    } else {
        promise.set_value(false);
    }

    return promise.get_future();
}

void ServiceImpl::SetMethodCallProcessingMode(ara::com::MethodCallProcessingMode mode)
{
    common::logger().LogInfo() << "SetMethodCallProcessingMode";
    std::lock_guard<std::mutex> guard(requestsMutex_);
    // execute remaining requests in case we're switching away from kPoll
    if ((requestProcessingMode_ == MethodCallProcessingMode::kPoll) && (mode != MethodCallProcessingMode::kPoll)) {
        CollectPendingRequests();
        request_t request;
        while (pendingRequests_.try_pop(request)) {
            request.second->ProcessRequest(request.first);
        }

        if (mode == MethodCallProcessingMode::kEvent) {
            common::logger().LogInfo() << "SetMethodCallProcessingMode to kEvent";
            StartWorkers();
        } else {
            common::logger().LogInfo() << "SetMethodCallProcessingMode to kEventSingleThread";
        }
    } else if ((requestProcessingMode_ == MethodCallProcessingMode::kEvent)
        && (mode != MethodCallProcessingMode::kEvent)) {
        StopWorkers();
        if (mode == MethodCallProcessingMode::kEvent) {
            common::logger().LogInfo() << "SetMethodCallProcessingMode to kEvent";
        } else {
            common::logger().LogInfo() << "SetMethodCallProcessingMode to kPoll";
        }
    }

    requestProcessingMode_ = mode;
}

void ServiceImpl::Execute(MethodImplBase* method, typename MethodImplBase::requestId_t requestId)
{
    common::logger().LogInfo() << "ServiceImpl::Execute called";
    std::unique_lock<std::mutex> lock(requestsMutex_);
    if (requestProcessingMode_ == MethodCallProcessingMode::kEventSingleThread) {
        common::logger().LogInfo() << "kEventSingleThread: calling method ProcessRequest with ID" << requestId;
        lock.unlock();
        method->ProcessRequest(requestId);
    } else if (requestProcessingMode_ == MethodCallProcessingMode::kEvent) {
        common::logger().LogInfo() << "kEvent: calling method ProcessRequest with ID" << requestId;
        common::logger().LogInfo() << "GetPendingRequestsIds";
        auto requests = method->GetPendingRequestsIds();
        lock.unlock();
        for (auto request : requests) {
            common::logger().LogInfo() << "request:" << request;
            pendingRequests_.empty_and_push(std::make_pair(request, method));
        }
        {
            std::lock_guard<std::mutex> mlock(threadLock_);
            startProcessing_ = true;
        }
        cond_.notify_one();
    } else {
        // do nothing in kPoll mode
        lock.unlock();
        common::logger().LogInfo() << "ServiceImpl::Execute kPoll for Id:" << requestId;
    }
}

bool ServiceImpl::IsOffered() const
{
    return offered_;
}

void ServiceImpl::CollectPendingRequests()
{
    pending_requests_t pendingRequests;

    for (auto method : methods_) {
        auto requests = method->GetPendingRequestsIds();
        for (auto request : requests) {
            pendingRequests_.empty_and_push(std::make_pair(request, method));
        }
    }
}

void ServiceImpl::StartWorkers()
{
    common::logger().LogInfo() << "ServiceImpl::StartWorkers";
    for (std::uint32_t i = 0; i < g_workerThreadAmount; i++) {
        workerThreads_.emplace_back(std::thread(&ServiceImpl::ProcessRequestTask, this, i));
    }
}

void ServiceImpl::StopWorkers()
{
    common::logger().LogInfo() << "ServiceImpl::StopWorkers start";
    {
        std::lock_guard<std::mutex> mlock(threadLock_);
        shutdownWorker_ = true;
    }
    cond_.notify_all();

    for (auto& worker : workerThreads_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    workerThreads_.clear();
    shutdownWorker_ = false;
    common::logger().LogInfo() << "ServiceImpl::StopWorkers end";
}

void ServiceImpl::ProcessRequestTask(uint32_t threadNum)
{
    common::logger().LogInfo() << "ProcessRequestTask" << threadNum << "started";
    while (true) {
        std::unique_lock<std::mutex> mlock(threadLock_);
        cond_.wait(mlock, [this] { return startProcessing_ || shutdownWorker_; });
        if (!shutdownWorker_) {
            common::logger().LogInfo() << "ProcessRequestTask" << threadNum << "start processing";
            startProcessing_ = false;
            mlock.unlock();
            request_t request;
            while (pendingRequests_.try_pop(request)) {
                common::logger().LogInfo()
                    << "ProcessRequestTask" << threadNum << "processing request id:" << request.first;
                request.second->ProcessRequest(request.first);
            }
            common::logger().LogInfo() << "ProcessRequestTask finished processing";
        } else {
            common::logger().LogInfo() << "ProcessRequestTask" << threadNum << "terminates";
            mlock.unlock();
            break;
        }
    }
}

}  // namespace skeleton
}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara
