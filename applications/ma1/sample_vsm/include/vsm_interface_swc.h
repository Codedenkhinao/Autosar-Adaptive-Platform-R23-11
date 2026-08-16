#ifndef ARA_UCM_VSM_SAMPLE_APP_INTERFACE_SWC_H_
#define ARA_UCM_VSM_SAMPLE_APP_INTERFACE_SWC_H_

#include <memory>
#include <mutex>

#include "ara/log/logger.h"

#include "ara/vucm/vehiclestatemanagerinterface_proxy.h"
#include "ara/vucm/impl_type_campaignstatetype.h"

class VsmInterfaceSwc
{
public:
    VsmInterfaceSwc(std::shared_ptr<ara::vucm::proxy::VehicleStateManagerInterfaceProxy>& proxy,
        ara::log::Logger& logger);
    VsmInterfaceSwc(const VsmInterfaceSwc&) = delete;
    VsmInterfaceSwc& operator=(const VsmInterfaceSwc&) = delete;
    VsmInterfaceSwc(VsmInterfaceSwc&&) = delete;
    VsmInterfaceSwc& operator=(VsmInterfaceSwc&&) = delete;
    ~VsmInterfaceSwc();

    std::atomic_bool areSafetyConditionsAvailable_{false};
    std::atomic_bool isVehCheckResNeeded_{false};
    std::uint32_t rolloutStepNumber_{0};

private:
    /// @uptrace{SWS_UCM_CONSTR_00005, 45da5d8ac5a2befab3e93930aec1590c3de146a5}
    /// @uptrace{SWS_UCM_CONSTR_00009, 6f820ae7c0a4f0aa334fbce8586133e9f88ebd88}
    void EstablishSubscriptions();

    std::shared_ptr<ara::vucm::proxy::VehicleStateManagerInterfaceProxy> proxy_;
    ara::vucm::VehicleConditionCollectionType safetyConditions_;
    ara::vucm::CampaignStateType campaignState_;
    std::mutex mutexSafetyStates_;
    std::mutex mutexVehicleCheck_;
    std::mutex mutexCampaignState_;
    std::mutex mutexSafetyConditions_;
    ara::log::Logger& logger_;
};

#endif  // ARA_UCM_VSM_SAMPLE_APP_INTERFACE_SWC_H_
