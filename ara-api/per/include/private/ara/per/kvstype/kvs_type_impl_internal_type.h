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

#ifndef ARA_PER_KVSTYPE_KVS_TYPE_IMPL_INTERNAL_TYPE_H_
#define ARA_PER_KVSTYPE_KVS_TYPE_IMPL_INTERNAL_TYPE_H_

#include <list>
#include <memory>

#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/per/kvstype/kvs_type.h"

namespace ara
{
namespace per
{
namespace kvstype
{

/// @brief KVSType internals
///
/// This keeps different lists for the stored internal values,
/// one for primitive types, one for KvsTypes and one for strings.
/// Depending on the state of the InternalType, functions
/// in this class behave differently by using one of these lists.
class KvsTypeInternalType
{
public:
    /// @brief The list of types supported.
    enum class InternalType
    {
        kNotSet,
        kDouble,
        kInt64,
        kUInt64,
        kBool,
        kObject,
        kString
    };

    /// @brief Construct an object representing the internals of a KvsType object.
    KvsTypeInternalType();
    /// @brief Construct an object representing the internals of a KvsType object around a double.
    ///
    /// @param aDouble
    explicit KvsTypeInternalType(double aDouble);
    /// @brief Construct an object representing the internals of a KvsType object around a std::int64_t.
    ///
    /// @param aInteger
    explicit KvsTypeInternalType(std::int64_t aInteger);
    /// @brief Construct an object representing the internals of a KvsType object around a std::uint64_t.
    ///
    /// @param aUnsignedInteger
    explicit KvsTypeInternalType(std::uint64_t aUnsignedInteger);
    /// @brief Construct an object representing the internals of a KvsType object around a bool.
    ///
    /// @param aBoolean
    explicit KvsTypeInternalType(bool aBoolean);
    /// @brief Construct an object representing the internals of a KvsType object around a KvsType.
    ///
    /// @param aKvsObj
    explicit KvsTypeInternalType(KvsType& aKvsObj);
    /// @brief Construct an object representing the internals of a KvsType object around a string.
    ///
    /// @param str
    explicit KvsTypeInternalType(const ara::core::String& str);
    ~KvsTypeInternalType() = default;

    /// @brief Add given @a d to the appropriate list.
    ///
    /// @param d the double that is to be added
    /// @throws std::logic_error if a type mismatch between given value and the stored InternalType occurs
    ara::core::Result<void> Add(double d) noexcept;

    /// @brief Add given @a i to the appropriate list.
    ///
    /// @param i the std::int64_t that is to be added
    ara::core::Result<void> Add(std::int64_t i) noexcept;

    /// @brief Add given @a u to the appropriate list.
    ///
    /// @param u the std::uint64_t that is to be added
    ara::core::Result<void> Add(std::uint64_t u) noexcept;

    /// @brief Add given @a b to the appropriate list.
    ///
    /// @param b the bool that is to be added
    ara::core::Result<void> Add(bool b) noexcept;

    /// @brief Add given @a aKvsObj to the appropriate list.
    ///
    /// @param aKvsObj the KvsType that is to be added
    ara::core::Result<void> Add(const KvsType& aKvsObj) noexcept;

    /// @brief Add given @a str to the appropriate list.
    ///
    /// @param str the string that is to be added
    ara::core::Result<void> Add(const ara::core::String& str) noexcept;

    /// @brief Access the stored bool value directly.
    ///
    /// @returns the stored value
    ara::core::Result<bool> GetBool() const noexcept;

    /// @brief Access the stored double value directly.
    ///
    /// @returns the stored value
    ara::core::Result<double> GetDouble() const noexcept;

    /// @brief Access the stored int value directly.
    ///
    /// @returns the stored value
    ara::core::Result<std::int64_t> GetInt() const noexcept;

    /// @brief Access the stored uint value directly.
    ///
    /// @returns the stored value
    ara::core::Result<std::uint64_t> GetUint() const noexcept;

    /// @brief Access the stored string value directly.
    ///
    /// @returns the stored value
    ara::core::Result<ara::core::String> GetString() const noexcept;

    /// @brief Access the next stored bool value.
    ///
    /// @returns the stored value
    ara::core::Result<bool> GetBoolNext() noexcept;

    /// @brief Access the next stored double value.
    ///
    /// @returns the stored value
    ara::core::Result<double> GetDoubleNext() noexcept;

    /// @brief Access the next stored int value.
    ///
    /// @returns the stored value
    ara::core::Result<std::int64_t> GetIntNext() noexcept;

    /// @brief Access the next stored uint value.
    ///
    /// @returns the stored value
    ara::core::Result<std::uint64_t> GetUintNext() noexcept;

    /// @brief Access the next stored KvsType value.
    ///
    /// @returns the stored value
    ara::core::Result<KvsType> GetKvsTypeNext() noexcept;

    /// @brief Access the next stored string value.
    ///
    /// @returns the stored value
    ara::core::Result<ara::core::String> GetStringNext() noexcept;

    /// @brief Get the size of the appropriate list that fits the stored InternalType.
    ///
    /// @returns the appropriate size
    std::size_t GetSize() const noexcept;

    /// @brief Get the stored InternalType.
    ///
    /// @returns the stored InternalType object
    InternalType GetType() const noexcept;

    /// @brief Reset all list iterators to point at the beginning.
    void resetGetter() noexcept;

    /// @brief Save the information that given KvsType was parsed as array.
    ///
    /// @param value the flag that indicates whether given KvsType was parsed as array
    void SetParsedAsArray(bool value) noexcept;

    /// @brief Access the information whether given KvsType was parsed as string
    ///
    /// @returns the queried flag
    bool GetParsedAsArray() const noexcept;

private:
    /// @brief Smart union for handling supported primitive types.
    union Types
    {
        /// @brief Store a bool in the union
        Types(bool b)
            : uBool_(b)
        { }
        /// @brief Store a double in the union
        Types(double d)
            : uDouble_(d)
        { }
        /// @brief Store a std::int64_t in the union
        Types(std::int64_t i64)
            : uInt_(i64)
        { }
        /// @brief Store a std::uint64_t in the union
        Types(std::uint64_t u64)
            : uUint_(u64)
        { }

        /// @brief The saved bool
        bool uBool_;
        /// @brief The saved double
        double uDouble_;
        /// @brief The saved std::int64_t
        std::int64_t uInt_;
        /// @brief The saved std::uint64_t
        std::uint64_t uUint_;
    };

    /// @brief Internal constructor used by other constructor for common initialization
    explicit KvsTypeInternalType(InternalType type);

    /// @brief Retrieve the next stored Types value form the primitive types list
    ///
    /// @returns the next Types object
    ara::core::Result<Types> getNext();
    /// @brief Represents the common type of actually stored values.
    InternalType type_;
    /// @brief Holds stored values of primitive type.
    std::list<Types> list_;
    /// @brief Holds the state of the iterator for the primitive values list.
    std::list<Types>::iterator listIter_;
    /// @brief Holds stored values of KvsType type.
    std::list<KvsType> kvsobjectsList_;
    /// @brief Holds the state of the iterator for the KvsType values list.
    std::list<KvsType>::iterator kvsTypeIter_;
    /// @brief Holds stored values of string type.
    std::list<ara::core::String> stringArrayList_;
    /// @brief Holds the state of the iterator for the string values list.
    std::list<ara::core::String>::iterator stringArrayIter_;
    /// @brief Holds the state whether given KvsType was parsed as array.
    bool parsedAsArray_{false};
};

}  // namespace kvstype
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSTYPE_KVS_TYPE_IMPL_INTERNAL_TYPE_H_
