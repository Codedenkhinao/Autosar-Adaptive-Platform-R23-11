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

/// @file Mockable ipc client for testing

#ifndef ARA_IAM_INTERNAL_IPC_IPC_CLIENT_ADAPTER_MOCK_H_
#define ARA_IAM_INTERNAL_IPC_IPC_CLIENT_ADAPTER_MOCK_H_

#include <gmock/gmock.h>
#include "ipc_client_adapter_fake.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace ipc
{

class IPCClientAdapterImplMock : public IPCClientAdapterImplFake
{
public:
    IPCClientAdapterImplMock() = default;

    IPCClientAdapterImplMock(const IPCClientAdapterImplMock&) = delete;

    virtual ~IPCClientAdapterImplMock() override = default;

    using IPCClientAdapterImplFake::Connect;
    MOCK_METHOD4(Connect, ara::core::Result<void>(const ara::core::String&, const timeval&, const timeval&, const int));

    using IPCClientAdapterImplFake::Receive;
    MOCK_CONST_METHOD2(Receive, ara::core::Result<ssize_t>(void*, const std::size_t));

    using IPCClientAdapterImplFake::Send;
    MOCK_CONST_METHOD2(Send, ara::core::Result<void>(const void*, const std::size_t));
};

}  // namespace ipc
}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_IPC_IPC_CLIENT_ADAPTER_MOCK_H_
