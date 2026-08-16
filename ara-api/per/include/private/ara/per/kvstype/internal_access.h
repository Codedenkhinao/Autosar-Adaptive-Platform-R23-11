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

#ifndef ARA_PER_KVSTYPE_INTERNAL_ACCESS_H_
#define ARA_PER_KVSTYPE_INTERNAL_ACCESS_H_

#include <memory>

#include "ara/core/string.h"
#include "ara/per/kvstype/kvs_type.h"

#include "ara/per/kvsparser/json_parser.h"

namespace ara
{
namespace per
{
namespace kvstype
{

class KvsTypeInternalType;

/// @brief This class establishes access to the pointed-to implementation details by the impl_ptr of KVSType.
class InternalAccess
{
public:
    /// @brief Returns the pointed-to value of checksum_ for given KvsType.
    ///
    /// @param kvstype
    /// @returns
    static const ara::per::kvsparser::checksum_type_t& GetChecksum(const KvsType& kvstype) noexcept;

    /// @brief Updates the pointed-to value of checksum_ for given KvsType.
    ///
    /// @param kvstype
    /// @param checksum
    static void SetChecksum(const KvsType& kvstype, ara::per::kvsparser::checksum_type_t checksum) noexcept;

    /// @brief Returns the pointed-to value of documentation_ for given KvsType.
    ///
    /// @param kvstype
    /// @returns
    static const ara::core::String& GetDocumentation(const KvsType& kvstype) noexcept;

    /// @brief Updates the pointed-to value of documentation_ for given KvsType.
    ///
    /// @param kvstype
    /// @param documentation
    static void SetDocumentation(const KvsType& kvstype, ara::core::String const& documentation) noexcept;

    /// @brief Returns the pointed-to value of internal_type_ for given KvsType.
    ///
    /// @param kvstype
    /// @returns
    static const KvsType::Type& GetInternalType(const KvsType& kvstype) noexcept;

    /// @brief Updates the pointed-to value of internal_type_ for given KvsType.
    ///
    /// @param kvstype
    /// @param internalType
    static void SetInternalType(const KvsType& kvstype, KvsType::Type internalType) noexcept;

    /// @brief Returns the pointed-to value of internal_value_ for given KvsType.
    ///
    /// @param kvstype
    /// @returns
    static KvsTypeInternalType& GetInternalValue(const KvsType& kvstype) noexcept;

    /// @brief Updates the pointed-to value of internal_value_ for given KvsType.
    ///
    /// @param kvstype
    /// @param internalValue
    static void SetInternalValue(const KvsType& kvstype, const KvsTypeInternalType& internalValue) noexcept;

    /// @brief Returns the pointed-to value of key_ for given KvsType.
    ///
    /// @param kvstype
    /// @returns
    static const ara::core::String& GetKey(const KvsType& kvstype) noexcept;

    /// @brief Updates the pointed-to value of key_ for given KvsType.
    ///
    /// @param kvstype
    /// @param key
    static void SetKey(const KvsType& kvstype, ara::core::String const& key) noexcept;

    /// @brief Returns the pointed-to value of status_ for given KvsType.
    ///
    /// @param kvstype
    /// @returns
    static const KvsType::Status& GetStatus(const KvsType& kvstype) noexcept;

    /// @brief Updates the pointed-to value of status_ for given KvsType.
    ///
    /// @param kvstype
    /// @param status
    static void SetStatus(const KvsType& kvstype, KvsType::Status status) noexcept;

    // ##########################################
    // # Delegating method calls to the pointer #
    // ##########################################

    /// @brief Delegates the GetType() call to the underlying pointer.
    ///
    /// @param kvstype
    /// @returns the value that is retrieved from calling the function on the pointer
    static KvsType::Type GetType(const KvsType& kvstype) noexcept;

    /// @brief Delegates the getKvsTypeAsString() call to the underlying pointer.
    ///
    /// @param kvstype
    /// @param arg the argument to be passed to the delegated function call
    /// @returns the value that is retrieved from calling the function on the pointer
    static ara::core::String getKvsTypeAsString(const KvsType& kvstype, const KvsType::Type& arg) noexcept;

    /// @brief Delegates the getKvsTypeFromString() call to the underlying pointer.
    ///
    /// @param kvstype
    /// @param arg the argument to be passed to the delegated function call
    /// @returns the value that is retrieved from calling the function on the pointer
    static KvsType::Type getKvsTypeFromString(const KvsType& kvstype, const ara::core::String& arg) noexcept;
};

}  // namespace kvstype
}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KVSTYPE_INTERNAL_ACCESS_H_
