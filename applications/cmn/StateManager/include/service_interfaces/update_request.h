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

#ifndef APD_SM_STATE_MANAGEMENT_UPDATE_REQUEST_H_
#define APD_SM_STATE_MANAGEMENT_UPDATE_REQUEST_H_

#include "ara/sm/updaterequest_skeleton.h"
#include "update_handler.h"
#include <memory>

namespace apd
{
namespace sm
{

class UpdateHandler;

class UpdateRequestService : public ara::sm::skeleton::UpdateRequestSkeleton
{
    using Skeleton = ara::sm::skeleton::UpdateRequestSkeleton;

public:
    /// @brief Initializes a new instance of this service with the given instance id
    ///
    /// @param instanceId Instance identifier required by ara::com
    /// @param updateHandler The handler that will take the update requests and handles the update logic.
    explicit UpdateRequestService(ara::com::InstanceIdentifier instanceId,
        std::shared_ptr<UpdateHandler> updateHandler);

    /// @uptrace{SWS_SM_00203, e637501a5cd374f818804bffcd7db57fa04dbc1b}
    auto RequestUpdateSession() -> decltype(Skeleton::RequestUpdateSession()) override;

    /// @uptrace{SWS_SM_00205, 4843c6ad16f97a4ff205b4f964393c1e27a7736b}
    auto StopUpdateSession() -> decltype(Skeleton::StopUpdateSession()) override;

    /// @uptrace{SWS_SM_00206, acde219fb37270bdd30e68b7c414179bf67a809f}
    auto PrepareUpdate(const ::ara::sm::FunctionGroupListType& FunctionGroupList)
        -> decltype(Skeleton::PrepareUpdate(FunctionGroupList)) override;

    /// @uptrace{SWS_SM_00202, fea1e6a131d3d439fd41cff283f7880a69a4166f}
    auto ResetMachine() -> decltype(Skeleton::ResetMachine()) override;

    /// @uptrace{SWS_SM_00207, b2c166836896dd80954dfb90de8ee29f6036ed2b}
    auto VerifyUpdate(const ::ara::sm::FunctionGroupListType& FunctionGroupList)
        -> decltype(Skeleton::VerifyUpdate(FunctionGroupList)) override;

    /// @uptrace{SWS_SM_00208, 2f4908df2214dcbdf43952cfd15342c44b9a380c}
    auto PrepareRollback(const ::ara::sm::FunctionGroupListType& FunctionGroupList)
        -> decltype(Skeleton::PrepareRollback(FunctionGroupList)) override;

private:
    std::shared_ptr<UpdateHandler> updateHandler_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_STATE_MANAGEMENT_UPDATE_REQUEST_H_
