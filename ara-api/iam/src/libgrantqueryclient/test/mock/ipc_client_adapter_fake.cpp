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

#include "ipc_client_adapter_fake.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace ipc
{

const IPCClientAdapterImplFake::myGrantType IPCClientAdapterImplFake::myHasGrant(ara::exec::ProcessSpecifier("proc0"),
    ara::core::InstanceSpecifier("file0"));

const IPCClientAdapterImplFake::myGrantType IPCClientAdapterImplFake::myHasNotGrant(
    ara::exec::ProcessSpecifier("proc1"),
    ara::core::InstanceSpecifier("file1"));

ara::core::Result<void> IPCClientAdapterImplFake::Connect(const ara::core::String& serverIPCPath,
    const timeval& sendTimeout,
    const timeval& recvTimeout,
    const int type)
{
    isConnected = false;
    using res = ara::core::Result<void>;
    static_cast<void>(sendTimeout);
    static_cast<void>(recvTimeout);

    if (serverIPCPath != ara::iam::ifc::parameters::GetIPCServerPath()) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }

    if (ara::iam::ifc::parameters::kSocketType != type) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }

    isConnected = true;
    return res::FromValue();
}

ara::core::Result<ssize_t> IPCClientAdapterImplFake::Receive(void* buffer, const std::size_t buffer_size) const
{
    using res = ara::core::Result<ssize_t>;

    if (!isConnected) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }

    if (!hasGrant.has_value()) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }
    const ara::iam::ifc::grantqueryclient::GrantQueryResult result
        = (*hasGrant ? ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultHasGrant
                     : ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultDoesNotHaveGrant);

    hasGrant.reset();

    if (sizeof(result) < buffer_size) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }
    memcpy(buffer, &result, sizeof(result));
    return static_cast<ssize_t>(sizeof(result));
}

ara::core::Result<void> IPCClientAdapterImplFake::Send(const void* message, const std::size_t length) const
{
    using res = ara::core::Result<void>;
    hasGrant = false;

    if (!isConnected) {
        return res::FromError(ara::iam::ifc::ipc::IPCAdapterErrc::kError);
    }

    ara::core::Result<myGrantType> parseResult = myGrantType::SerializeRead(static_cast<const char*>(message), length);

    if (!parseResult.HasValue()) {
        return res::FromValue();
    };

    hasGrant = (parseResult.Value() == myHasGrant);
    return res::FromValue();
}

// Method can only be mocked with googletest >= 1.10
// MOCK_METHOD0(Disconnect, void(void));
void IPCClientAdapterImplFake::Disconnect(void) noexcept
{
    isConnected = false;
}

// MOCK_METHOD0(SendCredentials, ara::core::Result<void>(void));
ara::core::Result<void> IPCClientAdapterImplFake::SendCredentials(void)
{
    return ara::core::Result<void>::FromValue();
}

// MOCK_METHOD0(CheckConnection, bool(void));
bool IPCClientAdapterImplFake::CheckConnection(void) const
{
    return isConnected;
}

}  // namespace ipc
}  // namespace internal
}  // namespace iam
}  // namespace ara
