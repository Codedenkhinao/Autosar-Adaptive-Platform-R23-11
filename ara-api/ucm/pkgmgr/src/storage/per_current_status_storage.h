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

#ifndef ARA_UCM_PKGMGR_STORAGE_CURRENTSTATUSKVS_H_
#define ARA_UCM_PKGMGR_STORAGE_CURRENTSTATUSKVS_H_

#include "ara/per/key_value_storage.h"
#include "ara/ucm/packagemanagement_skeleton.h"
namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief A class represents a persistency storage (key-value database)
/// that is used to store and get the PackageManager current status and SoftwareCluster status.
class CurrentStatusKvs
{
public:
    /// @brief Creates a persistency KVS with a given model identifier
    ///
    /// @param modelIdentifier Identifier used to access KVS
    explicit CurrentStatusKvs(ara::core::StringView modelIdentifier) noexcept;

    /// @brief Creates empty storage (not connected to kvs) for testing purposes.
    CurrentStatusKvs() noexcept;

    /// @brief Stores UCM current status and SoftwareCluster status with the given key
    ///
    /// @param key Associated Key
    /// @param status Current Status and SoftwareCluster status to store
    template <typename value_type>
    void StoreStatus(ara::core::StringView key, const value_type& status) noexcept;

    /// @brief Retrieves UCM current status and SoftwareCluster SoftwareCluster
    ///
    /// @return Tuple of PackageManagementStatusType and SoftwareCluster paths
    ///
    /// @uptrace{SWS_UCM_00080, 991ce631c160135b0b6a340af2953b565a2706de}
    std::tuple<PackageManagementStatusType, ara::core::Vector<ara::core::String>> GetStatus() const noexcept;

    /// @brief Removes stored status from the storage
    void CleanStatus() noexcept;
    /// @brief CurrentStatus Key
    ara::core::StringView currentStatusKey{"currentStatus"};

private:
    /// @brief A shared handle to access key-value storage
    // ara::per::SharedHandle<ara::per::KeyValueStorage> kvs_;
};
template <typename value_type>
void CurrentStatusKvs::StoreStatus(ara::core::StringView key, const value_type& status) noexcept
{
    (void)key;
    (void)status;
    // if (kvs_) {
    //     kvs_->SetValue(key, status).ValueOrThrow();
    //     kvs_->SyncToStorage();
    // }
}
}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_STORAGE_CURRENTSTATUSKVS_H_
