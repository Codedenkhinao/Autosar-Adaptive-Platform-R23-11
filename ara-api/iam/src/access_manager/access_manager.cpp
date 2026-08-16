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

#include <thread>
#include <chrono>
#include <cstdint>
#include "ara/iam/ifc/parameters/ipc_parameters.h"
#include "ara/iam/ifc/grant/grant_constants.h"
#include "access_manager.h"
#include "grant_check_helper.h"

namespace ara
{
namespace iam
{
namespace internal
{

AccessManager::AccessManager(std::unique_ptr<ara::iam::ifc::ipc::IPCServerAdapterInterface> queryServer,
    std::unique_ptr<ara::iam::internal::GrantStorage> grantStorage,
    std::unique_ptr<ara::exec::ExecutionClient> execStateClient)
    : data_(std::make_shared<AccessManagerData>(std::move(queryServer),
        std::move(grantStorage),
        std::move(execStateClient),
        ara::log::CreateLogger("AMCX", "AccessManager class context")))
{ }

AccessManager::~AccessManager()
{ }

void AccessManager::RunEventLoop()
{
    if (!data_->grantStorage_ || !data_->grantStorage_->HasAnyGrants()) {
        data_->logger_.LogWarn() << "There are no grants which are allowed. All IAM requests will return forbidden.";
    }

    ReportStateRunning();

    data_->logger_.LogInfo() << "AM: Entering main event loop";
    ProcessGrantQueryRequests();
    data_->logger_.LogInfo() << "AM: Exiting main event loop";
}

void AccessManager::ReportStateRunning()
{
    try {
        if (data_->execStateClient_) {
            data_->execStateClient_->ReportExecutionState(ara::exec::ExecutionState::kRunning);
        }
    } catch (...) {
        data_->logger_.LogError() << "AM: Reporting application state \"Running\" to the EM has failed.";
        data_->execStateClient_.reset();
    }
}

bool AccessManager::InitServerAdapter(ara::iam::ifc::ipc::IPCServerAdapterInterface& server, ara::log::Logger& logger)
{
    logger.LogInfo() << "AccessManager trying to open ipc server \"" << ara::iam::ifc::parameters::GetIPCServerPath()
                     << "\"";

    return server.ConnectServerSocket(ara::iam::ifc::parameters::GetIPCServerPath(),
        ara::iam::ifc::parameters::GetServerSendTimeout(),
        ara::iam::ifc::parameters::GetServerReceiveTimeout(),
        ara::iam::ifc::parameters::kSocketType,
        false);
}

void AccessManager::ProcessGrantQueryRequests()
{
    while (!data_->terminationRequested_) {

        const timeval timeout{0, 500};
        const int clientSocketDescriptor = data_->queryServer_->EstablishNewClientConnection(timeout);

        if (clientSocketDescriptor > 0) {
            std::thread handlerThread(&AccessManager::HandleNewClientConnection, clientSocketDescriptor, data_);
            handlerThread.detach();
        }
        std::this_thread::yield();
    }
}

void AccessManager::HandleNewClientConnection(const int clientSocketDescriptor, std::shared_ptr<AccessManagerData> data)
{
    // Check if the data object is valid
    if (!data) {
        return;
    }

    // Check if the query server is avaliable
    if (!data->queryServer_) {
        return;
    }

    // The access manager does not need to obtain the pid of the original caller
    // of the FC which is using IAM. The FC cluster itself has to obtain the pid
    // of its caller and send this pid to the access manager.

    constexpr std::size_t buf_size = ara::iam::ifc::grant::kMaxSizeBytesGrantIPC;
    char buf[buf_size];
    const ara::core::Result<ssize_t> recv_result = data->queryServer_->Receive(buf, buf_size, clientSocketDescriptor);

    if (!recv_result.HasValue()) {
        data->logger_.LogError() << "AM: No message received";
        data->queryServer_->CloseClientConnection(clientSocketDescriptor);
        return;
    }

    if (0 > recv_result.Value()) {
        data->logger_.LogError() << "AM: Invalid message received";
        data->queryServer_->CloseClientConnection(clientSocketDescriptor);
        return;
    }

    // Process the request
    const ara::iam::ifc::grantqueryclient::GrantQueryResult reply
        = GrantCheckHelper(data->grantStorage_.get(), buf, static_cast<std::size_t>(recv_result.Value()), data->logger_)
              .GetResult();

    data->queryServer_->Send(&reply, sizeof(reply), clientSocketDescriptor);

    // finally close the socket.
    data->queryServer_->CloseClientConnection(clientSocketDescriptor);
}

void AccessManager::EndEventLoop()
{
    data_->terminationRequested_ = true;
    if (data_->queryServer_ != nullptr) {
        data_->queryServer_->CloseServerConnection();
    }
}

bool AccessManager::InitGrantStorage(ara::iam::internal::GrantStorage& grantStorage,
    const boost::filesystem::path& basePath,
    ara::log::Logger& logger)
{
    // Used path values of the manifest files to use starting from the folder /opt/<application>/
    const std::string kJsonFileSubPathGrants = "etc/access_control_list.json";
    const std::string kJsonFileSubPathProcess = "etc/EM_MANIFEST.json";

    logger.LogInfo() << "AccessManager trying to load grant files \"" << kJsonFileSubPathGrants
                     << "\" and process maninfests \"" << kJsonFileSubPathProcess << "\" from the base path \""
                     << basePath.c_str() << "\"";

    const ara::core::Result<void> res
        = grantStorage.AppendGrantsFromSubfolders(basePath, kJsonFileSubPathGrants, kJsonFileSubPathProcess, logger);

    if (res.HasValue()) {
        if (grantStorage.HasAnyGrants()) {
            logger.LogInfo() << grantStorage.GetGrantCount() << "grants loaded";
        } else {
            logger.LogInfo() << "No grants loaded. All access will be forbidden.";
        }

        return true;
    } else {
        logger.LogError() << "Error while loading grants.";
        return false;
    }
}  // namespace internal

}  // namespace internal
}  // namespace iam
}  // namespace ara
