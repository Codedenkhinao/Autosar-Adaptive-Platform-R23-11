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
/// @brief The header file for AccessManager

#ifndef ARA_IAM_INTERNAL_MANAGER_ACCESS_MANAGER_H_
#define ARA_IAM_INTERNAL_MANAGER_ACCESS_MANAGER_H_

#include <memory>
#include "boost/filesystem.hpp"
#include "ara/core/string_view.h"
#include "ara/core/string.h"
#include "ara/exec/execution_client.h"
#include "access_manager_data.h"

namespace ara
{
namespace iam
{
namespace internal
{

/// @brief Class to manage and distribute grant information.
///
/// Collects grant information from the corresponding manifest files and implements an event loop to answer IPC
/// requests for policy decisions. The requests contain class derived from the Grant base class describing the attempted
/// operation. The AccessManager first looks up if the requested grant is provided and send an answer back to the
/// sender.
///

class AccessManager
{
public:
    /// @brief Construct a new AccessManager object
    ///
    /// @param queryServer IPC connection
    /// @param grantStorage Storage of grants (for testing purposes the grantStorage my already containe some grants)
    /// @param execStateClient [optional] ExecutionClient
    AccessManager(std::unique_ptr<ara::iam::ifc::ipc::IPCServerAdapterInterface> queryServer,
        std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage,
        std::unique_ptr<ara::exec::ExecutionClient> execStateClient);

    /// @brief Destroy the Access Manager object
    ~AccessManager();

    /// @brief Run the Application Access Manager
    /// Use "RunEventLoop" to start the initialization sequence of the Application Access Manager
    /// leads to an endless running loop until a shutdown is initiated
    void RunEventLoop();

    /// @brief Requests that the event loop is terminated at the next opportunity.
    void EndEventLoop();

    /// @brief Initialize the IPCServerAdapterInterface with the default parameters
    ///
    /// @param server IPCServerAdapterInterface which is initialized
    /// @param logger logger
    /// @returns true, if successful
    static bool InitServerAdapter(ara::iam::ifc::ipc::IPCServerAdapterInterface& server, ara::log::Logger& logger);

    /// @brief Initialize the GrantStorage with the default parameters
    ///
    /// @param grantStorage GrantStorage in which the grants will be stored
    /// @param basePath Path to the folder containing the file with all grants
    /// @param logger logger
    /// @returns true, if successful
    static bool InitGrantStorage(ara::iam::internal::GrantStorage& grantStorage,
        const boost::filesystem::path& basePath,
        ara::log::Logger& logger);

protected:
    /// @brief Report to the EM that the AM has started.
    void ReportStateRunning();

    /// @brief Reads and grant new requests coming in via IPC in a loop
    void ProcessGrantQueryRequests();

    /// @brief Establish a new client connection and answer the corresponding request.
    ///
    /// @param clientSocketDescriptor  The descriptor of the socket that can be used to communicate with the given
    ///                                  client.
    /// @param data Shared pointer to the data which may needs to be accessed
    static void HandleNewClientConnection(const int clientSocketDescriptor, std::shared_ptr<AccessManagerData> data);

    const std::shared_ptr<AccessManagerData> data_;  ///< Data which may be referenced in multiple threads
};

}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_MANAGER_ACCESS_MANAGER_H_
