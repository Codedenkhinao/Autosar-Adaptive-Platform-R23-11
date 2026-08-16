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

#ifndef PACKAGE_MANAGER_PROCESSEXECUTOR_H
#define PACKAGE_MANAGER_PROCESSEXECUTOR_H

// std
#include <vector>
// boost
// ara
#include "ara/core/future.h"
#include "ara/log/logger.h"
// ucm-libs
// pkgmgr
#include "ara/ucm/impl_type_transferidtype.h"  // TransferIdType

namespace ara
{
namespace ucm
{
namespace libs
{
class Filesystem;
}
namespace pkgmgr
{

class FileSystemSWCLManager;
class FsmManager;
class SoftwarePackageManager;
class SoftwarePackageParser;
class UcmInternalInfo;
class CurrentStatusKvs;

class ExecutorOfProcessSwPackage
{
public:
    ExecutorOfProcessSwPackage() noexcept = default;
    virtual ~ExecutorOfProcessSwPackage() = default;

    ExecutorOfProcessSwPackage(ExecutorOfProcessSwPackage&&) = delete;
    ExecutorOfProcessSwPackage& operator=(ExecutorOfProcessSwPackage&&) = delete;
    ExecutorOfProcessSwPackage(ExecutorOfProcessSwPackage&) = delete;
    ExecutorOfProcessSwPackage& operator=(ExecutorOfProcessSwPackage&) = delete;

    /// @brief Processing of a sofware package
    ///
    /// @param id Transfer ID of the package to be processed.
    ///
    /// @return The result of of processing this sw package, which specifies if the
    /// application has been successfully installed.
    ///
    /// @uptrace{SWS_UCM_00001, 9da6dc21e02d92b81d6f3b264ab6b54301c0811b}
    /// @uptrace{SWS_UCM_00161, d180f7488021029b3edfed4d88d943493aad40ee}
    /// @uptrace{SWS_UCM_00166, 7afbfdfdeb96cf8de75f151455606f7d868449de}
    /// @uptrace{SWS_UCM_00168, 161e1b696aa2e268b5342badbe3c8c7f0c4f369a}
    /// @uptrace{SWS_UCM_00169, 51597354432dd982fa90293244f74f17be25e9fe}
    /// @uptrace{SWS_UCM_00150, 3cd4c71afe3d8f9fbdf8eda5798b73fbcd72d205}
    /// @uptrace{SWS_UCM_00104, 2d7ce69b7131d0dcc222d3e04df8f325841ef784}
    /// @uptrace{SWS_UCM_00191, 08da5db248692475e39ef37f6a77bde718a241e8}
    /// @uptrace{SWS_UCM_00195, 0f55eb55b75c1e8abd39d075467d2d7e875fc6db}
    /// @uptrace{SWS_UCM_00196, 86beafc62a0e47d0f0b3ff1cf03e4d2e072f74d6}
    /// @uptrace{SWS_UCM_00165, 9bc3a9d37f8c90f33aa649144a3c0b672a374a0e}
    /// @uptrace{SWS_UCM_00218, a26d2b73cb1ff06625357db0e003569feba066b7}
    /// @uptrace{SWS_UCM_00219, cec914634d1568f8edeb468c231185f92a48d8fd}
    /// TODO: Implement retry strategies AR-115917
    /// @uptrace{SWS_VUCM_00297}
    /// TODO: Implement IncompatibleDelta
    /// @uptrace{SWS_UCM_00231}
    /// TODO: This is only implementable in streaming. For non-streaming, we extract already in
    /// TransferExit and no extraction buffer is needed within ProcessSwPackage therefore
    /// @uptrace{SWS_UCM_00217}
    /// TODO: Implement SoftwareClusterMissing
    /// @uptrace{SWS_UCM_00285}

    virtual ara::core::Result<void, ara::core::ErrorCode> ProcessSoftwarePackage(const libs::Filesystem& fs,
        const TransferIdType& id,
        FileSystemSWCLManager& swclManager,
        SoftwarePackageManager& swpManager,
        SoftwarePackageParser& parser,
        CurrentStatusKvs& CurrentStatusKvs,
        const UcmInternalInfo& info,
        ara::log::Logger& log) noexcept;

    virtual ara::core::Future<void> runInThread(FsmManager& fsm,
        TransferIdType const& id,
        const UcmInternalInfo& info,
        std::unique_lock<std::mutex> lock) noexcept;

    core::String GetExtractionTargetDirectory(const core::String& fullFilePath) const noexcept;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // PACKAGE_MANAGER_PROCESSEXECUTOR_H
