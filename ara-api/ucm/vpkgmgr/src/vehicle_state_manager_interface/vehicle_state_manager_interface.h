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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_STATE_MANAGER_INTERFACE_H_
#define ARA_UCM_VPKGMGR_VEHICLE_STATE_MANAGER_INTERFACE_H_

// ara
#include "ara/core/promise.h"

// skeleton
#include "ara/vucm/vehiclestatemanagerinterface_skeleton.h"

#include "package_management_service/find_service.h"

namespace ara
{
namespace log
{
class Logger;
}  // namespace log
namespace vucm
{
namespace vpkgmgr
{

/// @uptrace{SWS_VUCM_01267, 1af1b75e8962a775679b9e108d48db413a67e589}
/// @uptrace{SWS_VUCM_00179, 2286608c2079c921fff4d023fff2a9627f557043}
/// @uptrace{SWS_VUCM_00183, d16631a944816d2b4fae9c17cdc787977d42fd7f}
class VehicleStateManagerInterface : public ara::vucm::skeleton::VehicleStateManagerInterfaceSkeleton
{
public:
    VehicleStateManagerInterface(VpmStateMachine& fsm, com::InstanceIdentifier instance_id);

    ~VehicleStateManagerInterface() override = default;

    ///@brief Method called by Vehicle State Manager Adaptive Application when safety state is changed
    ///
    ///@param[in] SafetyStates Safety conditions computed by the Vehicle State Manager Adaptive Application.
    ///@return ara::core::Future<void>
    /// @uptrace{SWS_VUCM_01109, fdd368ecd52aef4dcc0b8ed0eec8748abce0a76e}
    ara::core::Future<void> PublishSafetyState(const ara::vucm::VehicleConditionCollectionType& safetyStates) override;

    ///@brief Method for Vehicle State Manager to inform UCM Master of vehicle check resolution
    ///
    ///@param[in] VehicleCheckResolution Vehicle check resolution. True if check succeeded.
    ///@return ara::core::Future<void>
    ara::core::Future<void> VehicleCheck(const bool& vehicleCheckResolution) override;

private:
    VpmStateMachine& fsm_;
    log::Logger& log_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_STATE_MANAGER_INTERFACE_H_
