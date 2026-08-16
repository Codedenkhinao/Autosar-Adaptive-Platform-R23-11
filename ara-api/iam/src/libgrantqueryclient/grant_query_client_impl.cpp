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

#include "ara/iam/ifc/grant/grant_constants.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_client_impl.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_result.h"
#include "ara/iam/ifc/ipc/ipc_client_adapter_impl.h"
#include "ara/iam/ifc/parameters/ipc_parameters.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace grantqueryclient
{

namespace
{
const char* logCtxId = "GTQR";  ///< Context id for logging
const char* logCtxDescription = "IAMGrantQueryClientImpl class context";  ///< Description for logging
}  // namespace

IAMGrantQueryClientImpl::IAMGrantQueryClientImpl()
    : logger_{ara::log::CreateLogger(logCtxId, logCtxDescription)}
    , ipcClientAdapter(std::make_unique<ara::iam::ifc::ipc::IPCClientAdapterImpl>())
{ }

IAMGrantQueryClientImpl::IAMGrantQueryClientImpl(std::unique_ptr<ara::iam::ifc::ipc::IPCClientAdapterInterface> ipc)
    : logger_{ara::log::CreateLogger(logCtxId, logCtxDescription)}
    , ipcClientAdapter(std::move(ipc))
{ }

ara::core::Result<bool> IAMGrantQueryClientImpl::HasGrant(const ara::iam::ifc::grant::Grant& grant)
{
    using res = ara::core::Result<bool>;

    try {

        // Check if ClientAdapter is initialized
        if (!ipcClientAdapter) {
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        // Serialize request to buffer
        constexpr std::size_t buf_size = ara::iam::ifc::grant::kMaxSizeBytesGrantIPC;
        char buf[buf_size];

        // Write the given grant to the buffer
        const ara::core::Result<std::size_t> bytes_used = grant.Write(buf, buf_size);

        if (!bytes_used.HasValue()) {
            // Failed to serialize the given grant
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kMessageSize);
        }

        // For each query a new connection is opened. In Order to limit the amount
        // of connections each IAMGrantQueryClientImpl instance allows a single
        // query at a time.
        // If mutiple querys are desired multiple IAMGrantQueryClientImpl have to be created.
        std::unique_lock<std::mutex> lock(mutex);

        // Open the IPC Connection
        const ara::core::Result<void> resConnect
            = ipcClientAdapter->Connect(ara::iam::ifc::parameters::GetIPCServerPath(),
                ara::iam::ifc::parameters::GetClientSendTimeout(),
                ara::iam::ifc::parameters::GetClientSendTimeout(),
                ara::iam::ifc::parameters::kSocketType);

        // Check if the connection is really open
        if (!resConnect.HasValue()) {
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        // Send the Data
        const ara::core::Result<void> resSend = ipcClientAdapter->Send(buf, bytes_used.Value());

        if (!resSend.HasValue()) {
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        GrantQueryResult grantResult = GrantQueryResult::kQueryResultInvalidQuery;
        const ara::core::Result<ssize_t> resRecv = ipcClientAdapter->Receive(&grantResult, sizeof(grantResult));

        if (!resRecv.HasValue()) {

            if (resRecv.Error() == ara::iam::ifc::ipc::IPCAdapterErrc::kTimeout) {
                return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kTimeout);
            }

            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        // Disconnect the connection
        ipcClientAdapter->Disconnect();

        // Unlock the lock... the ipc connection will
        // not be used any longer
        lock.unlock();

        // Analyze the received data to return an output.
        if (resRecv.Value() < 0 || static_cast<std::size_t>(resRecv.Value()) != sizeof(grantResult)) {
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        // Analyze the received data to return an output.
        if (resRecv.Value() < 0 || static_cast<std::size_t>(resRecv.Value()) != sizeof(grantResult)) {
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        // Check for errors
        if (GrantQueryResult::kQueryResultInvalidQuery == grantResult) {
            return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
        }

        return (GrantQueryResult::kQueryResultHasGrant == grantResult);
    } catch (const std::exception& e) {
        logger_.LogError() << "GTQR: Caught exception in function " << __func__ << ": " << e.what();
        return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
    } catch (...) {
        logger_.LogError() << "GTQR: Caught unkown exception in function " << __func__;
        return res::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
    }
}

}  // namespace grantqueryclient
}  // namespace ifc
}  // namespace iam
}  // namespace ara
