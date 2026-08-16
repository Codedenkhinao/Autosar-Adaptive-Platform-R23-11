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

#ifndef ARA_PER_KEY_VALUE_STORAGE_KEY_VALUE_STORAGE_IMPL_H_
#define ARA_PER_KEY_VALUE_STORAGE_KEY_VALUE_STORAGE_IMPL_H_

#include <list>
#include <memory>
#include <mutex>

#include "ara/core/map.h"
#include "ara/core/result.h"
#include "ara/core/instance_specifier.h"
#include "ara/per/key_value_storage.h"
#include "ara/per/update.h"
#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/fileaccess/per_managed_physical_file.h"
#include "ara/per/kvsparser/json_parser.h"  // for kvs_items_t

namespace ara
{
namespace per
{

/// @brief key-value-storage internal implementation header
class KeyValueStorageImpl final : public KeyValueStorage
{
public:
    /// @brief Construct empty KeyValueStorageImpl object
    KeyValueStorageImpl();

    /// @brief Default destructor for KeyValueStorageImpl
    ~KeyValueStorageImpl() override;

    /// @brief Initialize KeyValueStorageImpl object using given database string.
    /// @param database the path to a file or the port prototype shortname as specified in the configuration.
    ara::core::Result<void> Initialize(const ara::core::InstanceSpecifier& port) noexcept;

    /// @brief Internal function to SetValue according to type.
    ara::core::Result<void> SetValueWithType(const ara::per::kvstype::KvsType& kvsObj) noexcept;

    /// @brief Internal function to SetInitValue according to type.
    ara::core::Result<void> SetInitValueWithType(const ara::per::kvstype::KvsType& kvsObj) noexcept;

    /// @brief ReadKeyValuePairs KeyValueStorageImpl object using given database string.
    /// @param database the path to a file or the port prototype shortname as specified in the configuration.
    static ara::core::Result<ara::per::kvsparser::kvs_items_t> ReadKeyValuePairs(
        const ara::core::InstanceSpecifier& port) noexcept;

    /// @brief Recover KeyValueStorageImpl object using given database string without any consistency guarantees.
    /// @param database the path to a file or the port prototype shortname as specified in the configuration.
    ara::core::Result<void> Recover(const ara::core::InstanceSpecifier& port) noexcept;

    /// @brief Reset KeyValueStorageImpl object using given database string to initial values in execution manifest.
    /// @param database the path to a file or the port prototype shortname as specified in the configuration.
    ara::core::Result<void> Reset(const ara::core::InstanceSpecifier& port) noexcept;

    /// @brief Sync KeyValueStorageImpl init data.
    ara::core::Result<void> SyncToStorageInitData() noexcept;

    template <typename T>
    ara::core::Result<void> SetInitValue(ara::core::StringView key, const T& value) noexcept
    {
        try {
            ara::core::Vector<std::uint8_t> bytestream;
            ara::per::serialization::Serializer<T> serializer(value);
            serializer.pushbackTo(bytestream);
            return StoreByteStream(key, std::move(bytestream));
        } catch (std::runtime_error& e) {
            return ara::core::Result<void>::FromError(PerErrc::kDataTypeMismatch);
        }
    }

    /// @copydoc KeyValueStorage::GetAllKeys() const noexcept
    ara::core::Result<ara::core::Vector<ara::core::String>> GetAllKeys() const noexcept override;

    /// @copydoc ara::per::KeyValueStorage::KeyExists(ara::core::StringView) const noexcept
    ara::core::Result<bool> KeyExists(ara::core::StringView key) const noexcept override;

    /// @copydoc KeyValueStorage::ResetKey(ara::core::StringView)
    ara::core::Result<void> ResetKey(ara::core::StringView key) noexcept override;

    /// @copydoc KeyValueStorage::RemoveKey(ara::core::StringView)
    ara::core::Result<void> RemoveKey(ara::core::StringView key) noexcept override;

    /// @copydoc KeyValueStorage::RecoverKey(ara::core::StringView)
    ara::core::Result<void> RecoverKey(ara::core::StringView key) noexcept override;

    /// @copydoc KeyValueStorage::RemoveAllKeys() noexcept
    ara::core::Result<void> RemoveAllKeys() noexcept override;

    /// @copydoc KeyValueStorage::SyncToStorage()
    ara::core::Result<void> SyncToStorage() noexcept override;

    /// @copydoc KeyValueStorage::DiscardPendingChanges()
    ara::core::Result<void> DiscardPendingChanges() noexcept override;

    ara::core::Result<std::uint64_t> Size() const noexcept
    {
        return database_.Size();
    }

protected:
    /// @brief Check if database is read-only.
    bool IsReadOnly() const noexcept;

    ara::core::Result<ara::core::Vector<std::uint8_t>> ReadByteStream(
        ara::core::StringView key) const noexcept override;
    ara::core::Result<void> StoreByteStream(ara::core::StringView key,
        const ara::core::Vector<std::uint8_t>& value) noexcept override;

private:
    ara::core::InstanceSpecifier specifier_;
    ara::per::ManagedFile database_;

    /// @brief Flag that shows whether the DB has changed or not.
    bool dbChanged_ = false;

    /// @brief Mutex used to enforce thread-safety.
    mutable std::mutex guard_;

    /// @brief The stored key-value-pairs in their storing order.
    ara::per::kvsparser::kvs_items_t kvsItemsInAddOrder_;
    /// @bief Maps keys to the corresponding KvsType object for faster access.
    ara::core::Map<ara::core::String, ara::per::kvsparser::kvs_items_t::iterator> kvsItemsMap_;
    ara::core::Result<std::int32_t> getRecoverySourceByBestEffort(
        const ara::core::InstanceSpecifier& specifier) noexcept;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KEY_VALUE_STORAGE_KEY_VALUE_STORAGE_IMPL_H_
