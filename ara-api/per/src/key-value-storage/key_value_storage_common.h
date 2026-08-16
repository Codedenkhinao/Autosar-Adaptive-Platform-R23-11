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

#ifndef ARA_PER_KEY_VALUE_STORAGE_KEY_VALUE_STORAGE_COMMON_H_
#define ARA_PER_KEY_VALUE_STORAGE_KEY_VALUE_STORAGE_COMMON_H_

#include "ara/per/kvstype/kvs_type.h"
#include "ara/per/per_error_domain.h"
#include "ara/core/result.h"
#include "ara/per/byte.h"

namespace ara
{
namespace per
{

/// @brief Convert given KvsType @a status to a KeyValueStorage Status object.
///
/// @param status the KvsType::Status to be converted
/// @returns the adequate KVS Status representation
ara::core::Result<void> ConvertKvsTypeStatus(const ara::per::kvstype::KvsType::Status& status)
{
#if defined(__GNUC__)
#    pragma GCC diagnostic push
#    pragma GCC diagnostic error "-Wswitch-enum"
#endif
    switch (status) {
    case ara::per::kvstype::KvsType::Status::kSuccess:
        return ara::core::Result<void>::FromValue();
    case ara::per::kvstype::KvsType::Status::kNotFound:
        return ara::core::Result<void>::FromError(ara::per::PerErrc::kKeyNotFound);
    case ara::per::kvstype::KvsType::Status::kIntegrityCorrupted:
        return ara::core::Result<void>::FromError(ara::per::PerErrc::kIntegrityCorrupted);
    case ara::per::kvstype::KvsType::Status::kGeneralError:
    default:
        ara::core::Abort("Invalid status");
    }
#if defined(__GNUC__)
#    pragma GCC diagnostic pop
#endif
}

/// @brief Save given array to a KvsType structure.
///
/// @paramt T the array type
/// @param value the array to be converted to a KvsType object
/// @returns the KvsType object created from @a value
template <class T>
ara::core::Result<ara::per::kvstype::KvsType> SaveArray(const T& value)
{
    using my_result_t = ara::core::Result<ara::per::kvstype::KvsType>;
    if (value.size() == 0) {
        ara::core::Abort("Empty array");
    }

    // Size at least one, make define the ara::per::kvstype::KvsType
    // to be to the type of parameter by taking the first value.
    auto it = value.begin();
    ara::per::kvstype::KvsType tmp(*it++);
    while (it != value.end()) {
        auto added = tmp.AddArrayItem(*it++);
        if (!added) {
            return my_result_t::FromError(added.Error());
        }
    }

    return my_result_t::FromValue(std::move(tmp));
}

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_KEY_VALUE_STORAGE_KEY_VALUE_STORAGE_COMMON_H_
