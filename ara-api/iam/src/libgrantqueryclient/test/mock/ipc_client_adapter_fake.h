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

/// @file Fake ipc client for testing

#ifndef ARA_IAM_INTERNAL_IPC_TEST_MOCK_CLIENT_ADAPTER_FAKE_H_
#define ARA_IAM_INTERNAL_IPC_TEST_MOCK_CLIENT_ADAPTER_FAKE_H_

#include <gmock/gmock.h>
#include "ara/core/optional.h"
#include "ara/iam/ifc/ipc/ipc_client_adapter_interface.h"
#include "ara/iam/ifc/ipc/ipc_adapter_error_domain.h"
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_result.h"
#include "ara/iam/ifc/parameters/ipc_parameters.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace ipc
{

class IPCClientAdapterImplFake : public ara::iam::ifc::ipc::IPCClientAdapterInterface
{
public:
    using myGrantType = ara::iam::ifc::grant::GrantDemoFC;

    static const myGrantType myHasGrant;

    static const myGrantType myHasNotGrant;

    IPCClientAdapterImplFake() = default;

    IPCClientAdapterImplFake(const IPCClientAdapterImplFake&) = delete;

    virtual ~IPCClientAdapterImplFake() override = default;

    ara::core::Result<void> Connect(const ara::core::String& serverIPCPath,
        const timeval& sendTimeout,
        const timeval& recvTimeout,
        const int type) override;

    ara::core::Result<ssize_t> Receive(void* buffer, const std::size_t buffer_size) const override;

    ara::core::Result<void> Send(const void* message, const std::size_t length) const override;

    void Disconnect(void) noexcept override;

    ara::core::Result<void> SendCredentials(void) override;

    bool CheckConnection(void) const override;

private:
    mutable ara::core::Optional<bool> hasGrant;
    mutable bool isConnected = false;
};

}  // namespace ipc
}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_IPC_TEST_MOCK_CLIENT_ADAPTER_FAKE_H_
