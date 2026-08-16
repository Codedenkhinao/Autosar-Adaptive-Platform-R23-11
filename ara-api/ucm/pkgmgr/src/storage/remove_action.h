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

#ifndef ARA_UCM_PKGMGR_STORAGE_REMOVE_ACTION_H_
#define ARA_UCM_PKGMGR_STORAGE_REMOVE_ACTION_H_

#include "storage/reversible_action.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
/// @brief uninstall the installation of the software package.
/// Since also the persistency kvs is removed together with the binary
/// this implementation implicitely fulfills SWS_UCM_00184
/// @uptrace{SWS_UCM_00184, 2d4810f4651e5bfe9d36d5cab89a660afe0547ac}
struct RemoveAction : public ReversibleAction
{
    using ReversibleAction::ReversibleAction;

    ara::core::String pathToPreviousSwclToRemove_;

    RemoveAction(const libs::Filesystem& fs,
        ara::core::StringView destinationPath,
        ara::core::StringView extractionPath,
        const SoftwarePackageManifest& manifest,
        const HistoryType& snapshot,
        ara::core::StringView actionPurposeForLog,
        TransferIdType const& id,
        ara::core::String const& pathToListOfAllProcesses,
        ara::log::Logger& log,
        std::unique_ptr<JsonHelper> jsonHelper) noexcept
        : ReversibleAction(fs,
            destinationPath,
            extractionPath,
            manifest,
            snapshot,
            actionPurposeForLog,
            id,
            pathToListOfAllProcesses,
            log,
            std::move(jsonHelper))
    { }

    /// @brief inherit SWCLReversibleAction virtual Execute function for removing action.
    ara::core::Result<void> Execute(const ara::core::Vector<SoftwareCluster>& swcls) noexcept override;

    /// @brief Revert removal changes.
    ///
    /// The software cluster is kept.
    ///
    /// @copydetails ReversibleAction::RevertChanges()
    ara::core::Result<void> RevertChanges() noexcept override;

    /// @brief Commit removal changes.
    ///
    /// The installed software cluster is finally removed.
    ///
    /// @copydetails ReversibleAction::CommitChanges()
    ara::core::Result<void> CommitChanges() noexcept override;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_STORAGE_REMOVE_ACTION_H_
