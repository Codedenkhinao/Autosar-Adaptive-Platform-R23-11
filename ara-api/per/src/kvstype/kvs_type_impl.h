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

#ifndef ARA_PER_KVSTYPE_KVS_TYPE_IMPL_H_
#define ARA_PER_KVSTYPE_KVS_TYPE_IMPL_H_

#include <memory>
#include <utility>

#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/kvsparser/json_parser.h"
#include "ara/per/kvstype/kvs_type_impl_internal_type.h"
#include "ara/per/utility/smartptr.h"

namespace ara
{
namespace per
{
namespace kvstype
{

/// @brief KVSType internal implementation
class KvsType::Impl final
{
public:
    // ##################################
    // # Actual impl of KvsType symbols #
    // ##################################

    /// @copydoc KvsType::KvsType()
    Impl();
    /// @copydoc KvsType::KvsType(bool)
    explicit Impl(bool value);
    /// @copydoc KvsType::KvsType(std::int8_t)
    explicit Impl(std::int8_t value);
    /// @copydoc KvsType::KvsType(std::int16_t)
    explicit Impl(std::int16_t value);
    /// @copydoc KvsType::KvsType(std::int32_t)
    explicit Impl(std::int32_t value);
    /// @copydoc KvsType::KvsType(std::int64_t)
    explicit Impl(std::int64_t value);
    /// @copydoc KvsType::KvsType(std::uint8_t)
    explicit Impl(std::uint8_t value);
    /// @copydoc KvsType::KvsType(std::uint16_t)
    explicit Impl(std::uint16_t value);
    /// @copydoc KvsType::KvsType(std::uint32_t)
    explicit Impl(std::uint32_t value);
    /// @copydoc KvsType::KvsType(std::uint64_t)
    explicit Impl(std::uint64_t value);
    /// @copydoc KvsType::KvsType(float)
    explicit Impl(float value);
    /// @copydoc KvsType::KvsType(double)
    explicit Impl(double value);
    /// @copydoc KvsType::KvsType(const ara::core::String&)
    explicit Impl(const ara::core::String& value);
    /// @copydoc KvsType::KvsType(const char*)
    explicit Impl(const char* value);
    /// @copydoc KvsType::KvsType(void*, std::size_t)
    Impl(void* data, std::size_t len);
    ~Impl() = default;

    /// @copydoc KvsType::GetBool()
    ara::core::Result<bool> GetBool() const noexcept;
    /// @copydoc KvsType::GetSInt()
    ara::core::Result<std::int32_t> GetInt() const noexcept;
    /// @copydoc KvsType::GetSInt64()
    ara::core::Result<std::int64_t> GetInt64() const noexcept;
    /// @copydoc KvsType::GetUInt()
    ara::core::Result<std::uint32_t> GetUInt() const noexcept;
    /// @copydoc KvsType::GetUInt64()
    ara::core::Result<std::uint64_t> GetUInt64() const noexcept;
    /// @copydoc KvsType::GetFloat()
    ara::core::Result<float> GetFloat() const noexcept;
    /// @copydoc KvsType::GetDouble()
    ara::core::Result<double> GetDouble() const noexcept;
    /// @copydoc KvsType::GetString()
    ara::core::Result<ara::core::String> GetString() const noexcept;
    /// @copydoc KvsType::GetBinary(void*, std::size_t)
    ara::core::Result<void> GetBinary(void* data, std::size_t len) const noexcept;

    /// @copydoc KvsType::AddArrayItem(const KvsType&)
    ara::core::Result<void> AddArrayItem(const KvsType& kvs) noexcept;
    /// @copydoc KvsType::GetKey()
    ara::core::String GetKey() const noexcept;
    /// @copydoc KvsType::GetStatus()
    KvsType::Status GetStatus() const noexcept;
    /// @copydoc KvsType::GetType()
    KvsType::Type GetType() const noexcept;
    /// @copydoc KvsType::IsSignedInteger()
    bool IsInteger() const noexcept;
    /// @copydoc KvsType::IsUnsignedInteger()
    bool IsUnsignedInteger() const noexcept;
    /// @copydoc KvsType::LogState()
    void LogState() const noexcept;
    /// @copydoc KvsType::SetKey(const ara::core::String&)
    void SetKey(const ara::core::String& name) noexcept;

    /// @brief Accesses the next item in the array.
    ///
    /// @returns the next item in the array
    ara::core::Result<KvsType> GetNextArrayItem();
    /// @brief Accesses the number of items currently stored.
    ///
    /// @returns the number of items currently stored
    std::size_t GetNumberOfArrayItems() const noexcept;
    /// @brief Resets the kvs array getter.
    ///
    /// The next value will be the first in the internal data structure
    void ResetArrayItemGetter();

    // ########################
    // # Additional functions #
    // ########################

    /// @brief Helper function for forward-creation of Impl object.
    ///
    /// @tparam Args the argument type of @a args
    /// @param args the arguments to be forwarded to the Impl constructor
    /// @returns a unique pointer to the created object
    template <typename... Args>
    static std::unique_ptr<Impl> perfectForwardCreate(Args&&... args)
    {
        return ara::per::smartptr::make_unique<Impl>(std::forward<Args>(args)...);
    }

private:
    friend class InternalAccess;

    /// @brief Return string presentation of given KVS type
    static ara::core::String getKvsTypeAsString(const KvsType::Type type);

    /// @brief Return KVS type from a string
    static KvsType::Type getKvsTypeFromString(const ara::core::String& str);

    /// @brief Key of the key-value pair
    ara::core::String key_;

    /// @brief CRC32 checksum
    ara::per::kvsparser::checksum_type_t checksum_;

    /// @brief Internal status of the stored key-value pair.
    Status status_;

    /// @brief Union container for numerical values
    KvsTypeInternalType internalValue_;

    /// @brief The type of the stored value.
    Type internalType_;

    /// @brief Optional documentation of the key-value pair.
    ara::core::String documentation_;

    /// @copydoc KvsType::AddArrayItem(const KvsType&)
    ara::core::Result<void> AddArrayItemInternal(const KvsType& kvs) noexcept;
};

}  // namespace kvstype
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSTYPE_KVS_TYPE_IMPL_H_
