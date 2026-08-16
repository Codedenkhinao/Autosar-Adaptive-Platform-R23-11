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

/// @brief Implementation of the DiagnosticRoutineService skeleton, which provides diagnostic services used by the
/// Diagnostic Manager.
///
/// This implementation specifically handles queries for the current MachineFG state and requests to change it.

#ifndef APD_SM_STATE_MANAGEMENT_DIAGNOSTIC_ROUTINES_H_
#define APD_SM_STATE_MANAGEMENT_DIAGNOSTIC_ROUTINES_H_

#include "ara/diag/routineservice_skeleton.h"
#include "state_request_buffer.h"
#include <memory>

namespace apd
{
namespace sm
{

using ara::diag::RoutineService;

class DiagnosticRoutineService : public ara::diag::skeleton::RoutineServiceSkeleton
{
    // Abstract skeleton class which is implemented here.
    using Skeleton = ara::diag::skeleton::RoutineServiceSkeleton;

public:
    /// @brief Constructor
    ///
    /// @param[in]   instanceId              Id of the SOME/IP service instance.
    /// @param[in]   stateRequestBuffer      A shared pointer to the global state request buffer.
    explicit DiagnosticRoutineService(const ara::com::InstanceIdentifier& instanceId,
        std::shared_ptr<StateRequestBuffer> stateRequestBuffer);

    /// @brief Destructor
    ~DiagnosticRoutineService();

    /// @brief Method called, when a diagnostic request to change to a new MachineFG state is issued.
    ///
    /// @param[in]   request                 Post-RID payload bytes, that contain the requested MachineFG state.
    ///
    /// @return      ara::core::Future       Holds no payload.
    auto Start(const ByteArray& request) -> decltype(Skeleton::Start(request)) override;

    /// Method called, when a query for the current MachineFG state is issued.
    ///
    /// @param[in]   request                 Post-RID payload bytes. Currently unused.
    ///
    /// @return      ara::core::Future       Holds the bytes of the string corresponding to the current MachineFG state.
    auto RequestResults(const ByteArray& request) -> decltype(Skeleton::RequestResults(request)) override;

    /// @brief Unused method.
    ///
    /// @param[in]   request                 Post-RID payload bytes. Currently unused.
    ///
    /// @return      ara::core::Future
    auto Stop(const ByteArray& request) -> decltype(Skeleton::Stop(request)) override;

    /// @brief Set the MachineFG state that is returned by a RequestResults call.
    ///
    /// @param[in]   state                   The latest state that StateManagement set MachineFG to.
    void SetCurrentMachineFGState(const ara::core::String& state);

private:
    std::shared_ptr<StateRequestBuffer> stateRequestBuffer_;

    ara::core::String currentMachineFGState_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_STATE_MANAGEMENT_DIAGNOSTIC_ROUTINES_H_
