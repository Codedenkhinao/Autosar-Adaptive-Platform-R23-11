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

#ifndef ARA_UCM_SM_ADAPTER_H_
#define ARA_UCM_SM_ADAPTER_H_

// ara
#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/future.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class UpdateRequestAdapter
{
public:
    UpdateRequestAdapter() noexcept = default;
    UpdateRequestAdapter(const UpdateRequestAdapter&) = delete;
    UpdateRequestAdapter& operator=(const UpdateRequestAdapter&) = delete;
    UpdateRequestAdapter(UpdateRequestAdapter&&) = delete;
    UpdateRequestAdapter& operator=(UpdateRequestAdapter&&) = delete;
    virtual ~UpdateRequestAdapter() = default;

    virtual bool Init() noexcept = 0;
    virtual ara::core::Future<void> StartUpdateSession() noexcept = 0;
    virtual void StopUpdateSession() noexcept = 0;
    virtual ara::core::Future<void> ResetMachine() noexcept = 0;
    virtual ara::core::Future<void> PrepareUpdate(
        const ara::core::Vector<ara::core::String>& FunctionGroupList) noexcept = 0;
    virtual ara::core::Future<void> VerifyUpdate(
        const ara::core::Vector<ara::core::String>& FunctionGroupList) noexcept = 0;
    virtual ara::core::Future<void> PrepareRollback(
        const ara::core::Vector<ara::core::String>& FunctionGroupList) noexcept = 0;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_SM_ADAPTER_H_
