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

#include "gmock/gmock.h"
#include "ara/exec/internal/process.h"

namespace test
{
class ProcessMock : public ara::exec::internal::Process
{
public:
    MOCK_METHOD(bool, Start, ());
    MOCK_METHOD(void, Term, ());
    MOCK_METHOD(void, Kill, ());
    MOCK_METHOD(ara::core::String, GetName, (), (const));
    MOCK_METHOD(pid_t, GetPid, (), (const));
    MOCK_METHOD(ara::core::String, GetExecutablePath, (), (const));
    MOCK_METHOD(std::uint32_t, GetExecutionError, (), (const, noexcept));
    MOCK_METHOD(const ara::core::String&, GetFunctionClusterAffiliation, (), (const, noexcept));
    MOCK_METHOD(const DependencyCollectionType&, GetDependencies, (), (const));
    MOCK_METHOD(ara::exec::internal::ProcessState, GetState, (), (const));
    MOCK_METHOD(ara::exec::internal::TerminationCause, GetTerminationCause, (), (const));
    MOCK_METHOD(std::uint32_t, GetNumberOfRestartAttempts, (), (const));
    MOCK_METHOD(bool, IsEnterTimeoutOver, (), (const));
    MOCK_METHOD(bool, IsExitTimeoutOver, (), (const));
    MOCK_METHOD(bool, IsPlatformApp, (), (const));
    MOCK_METHOD(void, SendMessageToStateClient, (ara::exec::internal::PipeMessage &&));
    MOCK_METHOD(void, SetProcessSpecifier, (ara::core::Optional<ara::exec::ProcessSpecifier>));
    MOCK_METHOD(ara::core::Optional<ara::exec::ProcessSpecifier>, GetProcessSpecifierFromManifest, (), (const));
    MOCK_METHOD(void, ProcessExecutionStateReport, ());
    MOCK_METHOD(ara::core::Optional<ara::exec::internal::PipeMessage>, GetStateClientRequest, ());
    MOCK_METHOD(void, HandleTermination, (int));
    MOCK_METHOD(int, GetExecStateReadEndFd, (), (const));
    MOCK_METHOD(int, GetStateClientRequestReadEndFd, (), (const));
    MOCK_METHOD(const ara::core::String, GetConfigShortName, (), (const, noexcept));
};
}  // namespace test
