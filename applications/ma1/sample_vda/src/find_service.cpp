#include <mutex>

#include "find_service.h"
#include "ara/log/logger.h"
#include "ara/core/future.h"
#include "ara/core/promise.h"

namespace apd
{
namespace ucm
{
namespace vda
{

using ara::vucm::proxy::VehicleDriverApplicationInterfaceProxy;

namespace internal
{

using OptionalHandle = ara::core::Optional<VehicleDriverApplicationInterfaceProxy::HandleType>;

static OptionalHandle FindServiceCallback(
    ara::com::ServiceHandleContainer<VehicleDriverApplicationInterfaceProxy::HandleType> handles,
    ara::log::Logger& logger)
{
    if (handles.size() == 1) {
        logger.LogInfo() << "Found one handle, instance:" << handles[0].GetInstanceId().ToString();
        return handles[0];
    } else {
        logger.LogError() << "Found" << handles.size() << "handles, but only one handle was expected";
        return {};
    }
}

}  // namespace internal

ara::core::Optional<ServiceProxyPtr> FindVehicleDriverApplicationInterfaceService(
    const ara::core::InstanceSpecifier& ucmMasterInstance)
{

    ara::core::Promise<void> signalPromise;
    auto signalFuture = signalPromise.get_future();
    auto& logger = ara::log::CreateLogger("FIND", "Find VDA Service Callback context");

    internal::OptionalHandle serviceInstanceHandle;

    const auto result = VehicleDriverApplicationInterfaceProxy::StartFindService(
        [&signalPromise, &logger, &serviceInstanceHandle](
            ara::com::ServiceHandleContainer<VehicleDriverApplicationInterfaceProxy::HandleType> handles,
            ara::com::FindServiceHandle findServiceHandle) {
            static std::once_flag flag;
            static_cast<void>(findServiceHandle);  // unused
            logger.LogInfo() << "Find VDA service handler is called";
            if (handles.empty()) {
                logger.LogInfo() << "No VDA service handles are available";
            } else {
                std::call_once(
                    flag,
                    [&serviceInstanceHandle, &signalPromise, &logger](auto foundHandles) {
                        serviceInstanceHandle = internal::FindServiceCallback(std::move(foundHandles), logger);
                        logger.LogInfo() << "Find VDA service stopped";
                        signalPromise.set_value();
                    },
                    std::move(handles));
            }
        },
        ucmMasterInstance);
    if (!result) {
        logger.LogError() << "StartFindService failed with error: " << result.Error();
        return {};
    }
    signalFuture.get();
    VehicleDriverApplicationInterfaceProxy::StopFindService(*result);

    if (serviceInstanceHandle) {
        return std::make_shared<VehicleDriverApplicationInterfaceProxy>(*serviceInstanceHandle);
    } else {
        return ara::core::nullopt;
    }
}

}  // namespace vda
}  // namespace ucm
}  // namespace apd
