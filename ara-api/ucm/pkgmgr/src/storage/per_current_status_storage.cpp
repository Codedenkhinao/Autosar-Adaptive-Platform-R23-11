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

#include "storage/per_current_status_storage.h"
#include "extraction/filesystem.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
CurrentStatusKvs::CurrentStatusKvs(ara::core::StringView modelIdentifier) noexcept
// : kvs_{ara::per::OpenKeyValueStorage(ara::core::InstanceSpecifier(modelIdentifier)).ValueOrThrow()}
{
    (void)modelIdentifier;
}

CurrentStatusKvs::CurrentStatusKvs() noexcept
// : kvs_{nullptr}
{ }

std::tuple<PackageManagementStatusType, ara::core::Vector<ara::core::String>> CurrentStatusKvs::GetStatus()
    const noexcept
{
    ara::core::Vector<ara::core::String> swclPath;
    swclPath.emplace_back(ara::core::String("whatever"));
    return std::make_tuple(ara::ucm::PackageManagementStatusType::kIdle, swclPath);
    // ara::ucm::libs::Filesystem fs;
    // PackageManagementStatusType pkgmgrStatus{PackageManagementStatusType::kIdle};
    // ara::core::Vector<ara::core::String> swclPath;
    // // open the persistency file which stores the PackageManager status and Swcl status
    // if ((kvs_) && (kvs_->KeyExists(currentStatusKey).ValueOrThrow())) {
    //     // get the CurrentStatus value
    //     pkgmgrStatus = kvs_->GetValue<ara::ucm::PackageManagementStatusType>(currentStatusKey).ValueOrThrow();
    //     auto keys = kvs_->GetAllKeys().ValueOrThrow();
    //     keys.erase(std::remove(keys.begin(), keys.end(), currentStatusKey), keys.end());
    //     for (auto const& key : keys) {
    //         // Fetch the Swcl status
    //         const auto swPkgStatus = kvs_->GetValue<ara::ucm::SwPackageStateType>(key).ValueOrThrow();
    //         // Currently supporting the CurrentStatus as kReady and Swcl status as kProcessed
    //         if ((pkgmgrStatus == ara::ucm::PackageManagementStatusType::kProcessing)
    //             && (swPkgStatus == ara::ucm::SwPackageStateType::kProcessing)) {
    //             fs.RemoveDirectory(key);
    //         } else {
    //             swclPath.emplace_back(key);
    //         }
    //     }
    // }
    // return std::make_tuple(pkgmgrStatus, swclPath);
}
void CurrentStatusKvs::CleanStatus() noexcept
{
    // if (kvs_) {
    //     const auto keys = kvs_->GetAllKeys().ValueOrThrow();
    //     for (auto const& key : keys) {
    //         kvs_->RemoveKey(key).ValueOrThrow();
    //         kvs_->SyncToStorage();
    //     }
    // }
}
}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
