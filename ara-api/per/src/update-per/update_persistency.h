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

#ifndef ARA_PER_UPDATEPER_UPDATE_PERSISTENCY_H_
#define ARA_PER_UPDATEPER_UPDATE_PERSISTENCY_H_

#include <cstdint>

#include "key_value_storage_impl.h"
#include "file_storage_impl.h"

#include "ara/core/instance_specifier.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/result.h"

using ara::per::kvsparser::kvs_items_t;

namespace ara
{
namespace per
{

std::function<void(const ara::core::InstanceSpecifier&, ara::core::String)>& dataUpdatecallback();

class UpdatePer
{
public:
    enum class PersistencyCollectionLevelUpdateStrategyEnum : std::uint32_t
    {
        kKeepExisting = 0,
        kDelete
    };

    enum class PersistencyElementLevelUpdateStrategyEnum : std::uint32_t
    {
        kOverwrite = 0,
        kKeepExisting,
        kDelete
    };

    static ara::core::Result<void> StoreExecutableSoftwareVersion();
    static ara::core::Result<std::uint32_t> KeyUpdateStrategy(const ara::core::InstanceSpecifier& specifier,
        ara::core::StringView key);
    static ara::core::Result<std::uint32_t> FileUpdateStrategy(const ara::core::InstanceSpecifier& specifier,
        ara::core::StringView fileName);
    static ara::core::Result<void> InstallAllKeyValueStorages();
    static ara::core::Result<void> InstallKeyValueStorage(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<void> UpdateAllKeyValueStorages();
    static ara::core::Result<void> UpdateKeyValueStorage(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<void> InstallAllFileStorages();
    static ara::core::Result<void> InstallFileStorage(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<void> UpdateAllFileStorages();
    static ara::core::Result<void> UpdateFileStorage(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<kvs_items_t> GetConsolidatedKvsPairs(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<ara::core::Vector<FileInitData>> GetConsolidatedFileInitData(
        const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<void> UpdateGlobalKvsInstances(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<void> UpdateGlobalFileStorageInstances(const ara::core::InstanceSpecifier& specifier);
    static ara::core::Result<void> CreateBackup();
    static ara::core::Result<void> RestoreBackup();
    static ara::core::Result<void> RemoveBackup();
    static ara::core::Result<void> InvokeDataUpdateCallback(ara::core::String const& execVersion);
    static ara::core::String ReadFromFile(ara::core::String const& filename);
    static bool PathExists(ara::core::String const& path);
    static std::uint64_t BackupSize(const ara::core::InstanceSpecifier& specifier);
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_UPDATEPER_UPDATE_PERSISTENCY_H_
