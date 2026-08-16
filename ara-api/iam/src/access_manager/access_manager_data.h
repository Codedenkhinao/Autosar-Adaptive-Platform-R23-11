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

/// @file
/// @brief Data storage for the access manager to be used for shared pointers

#ifndef ARA_IAM_INTERNAL_ACCESS_MANAGER_DATA_H_
#define ARA_IAM_INTERNAL_ACCESS_MANAGER_DATA_H_

#include <memory>
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"
#include "ara/iam/ifc/ipc/ipc_server_adapter_interface.h"
#include "grant_storage.h"

namespace ara
{
namespace iam
{
namespace internal
{

/// @brief Wrapper class to be stored as shared pointer
///
struct AccessManagerData
{
    /// @brief Construct a new AccessManagerData object
    ///
    /// @param queryServer IPCServerAdapterInterface
    /// @param grantStorage GrantStorage
    /// @param execStateClient ExecutionClient
    /// @param logger Logger
    AccessManagerData(std::unique_ptr<ara::iam::ifc::ipc::IPCServerAdapterInterface> queryServer,
        std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage,
        std::unique_ptr<ara::exec::ExecutionClient> execStateClient,
        ara::log::Logger& logger)
        : queryServer_(std::move(queryServer))
        , grantStorage_(std::move(grantStorage))
        , execStateClient_(std::move(execStateClient))
        , logger_(logger)
        , terminationRequested_(false)
    { }

    std::unique_ptr<ara::iam::ifc::ipc::IPCServerAdapterInterface>
        queryServer_;  ///< Instance of IPCServerAdapterInterface
    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage_;  ///< Instance of GrantStorage
    std::unique_ptr<ara::exec::ExecutionClient>
        execStateClient_;  ///< Used to communicate to the EM whether the AM is running.
    ara::log::Logger& logger_;  ///< Logger instance for logging messages
    std::atomic_bool terminationRequested_;  ///< If this is set to true, for example by the signal handler, the event
                                             ///< loop will terminate itself.
};

}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_ACCESS_MANAGER_DATA_H_
