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

#include "ara/ucm/impl_type_historytype.h"
#include "ara/ucm/impl_type_resulttype.h"

#include "boost_property_tree_json_helper.h"

#include "action_generator.h"
#include "install_action.h"
#include "remove_action.h"
#include "update_action.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

std::unique_ptr<ReversibleAction> ActionGenerator::operator()(const libs::Filesystem& fs,
    const ara::core::String& destinationPath,
    const ara::core::String& extractionPath,
    const SoftwarePackageManifest& manifest,
    HistoryType const& snapshot,
    TransferIdType const& id,
    ara::core::String const& processesListFile,
    ara::log::Logger& log) const noexcept
{
    const ara::core::String swclPathWithVersion = destinationPath + "/" + snapshot.name + "/" + snapshot.version;
    std::unique_ptr<JsonHelper> jsonHelper = std::make_unique<BoostPropertyTreeJsonHelper>();

    switch (snapshot.action) {
    case ActionType::kInstall:
        log.LogInfo() << ara::core::String("Install action [id=") + std::to_string(static_cast<int>(id))
                + ",SWCL=" + snapshot.name + ",ver=" + snapshot.version + "]"
                      << "is created";

        return std::make_unique<InstallAction>(fs,
            swclPathWithVersion,
            extractionPath,
            manifest,
            snapshot,
            ara::core::String("Install action [id=") + std::to_string(static_cast<int>(id)) + "]",
            id,
            processesListFile,
            log,
            std::move(jsonHelper));
        break;
    case ActionType::kRemove:
        log.LogInfo() << ara::core::String("Remove action [id=") + std::to_string(static_cast<int>(id))
                + ",SWCL=" + snapshot.name + "]"
                      << "is created";

        return std::make_unique<RemoveAction>(fs,
            swclPathWithVersion,
            extractionPath,
            manifest,
            snapshot,
            ara::core::String("Remove action [id=") + std::to_string(static_cast<int>(id)) + "]",
            id,
            processesListFile,
            log,
            std::move(jsonHelper));
        break;
    case ActionType::kUpdate:
        log.LogInfo() << ara::core::String("Update action [id=") + std::to_string(static_cast<int>(id))
                + ",SWCL=" + snapshot.name + ",ver=" + snapshot.version + "]"
                      << "is created";

        return std::make_unique<UpdateAction>(fs,
            swclPathWithVersion,
            extractionPath,
            manifest,
            snapshot,
            ara::core::String("Update action [id=") + std::to_string(static_cast<int>(id)) + "]",
            id,
            processesListFile,
            log,
            std::move(jsonHelper));
        break;
    default:
        return nullptr;
        break;
    }
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
