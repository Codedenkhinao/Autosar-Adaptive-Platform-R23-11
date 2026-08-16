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

/// @file
/// @brief Helper class to check if a grant has been given

#ifndef ARA_IAM_INTERNAL_GRANT_CHECK_HELPER_H_
#define ARA_IAM_INTERNAL_GRANT_CHECK_HELPER_H_

#include "ara/log/logger.h"
#include "ara/core/result.h"
#include "ara/iam/ifc/grant/grant.h"
#include "ara/iam/ifc/grant/grant_parser.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_result.h"
#include "grant_storage.h"

namespace ara
{
namespace iam
{
namespace internal
{

/// @brief Helper glass to check if a grant is given or not
///
class GrantCheckHelper
{
public:
    /// @brief deleted
    GrantCheckHelper() = delete;

    /// @brief deleted
    GrantCheckHelper(const GrantCheckHelper&) = delete;

    /// @brief Construct a new Grant Check Helper object
    ///
    /// @note  In the call of the constructor it is already checked if the grant has been given
    ///
    /// @param grant_storage_ Pointer to GrantStorage
    /// @param buf Buffer containing the grant
    /// @param buf_length Length of the buffer
    /// @param logger_ Reference to logger instance
    GrantCheckHelper(const ara::iam::internal::GrantStorage* grant_storage_,
        const char* buf,
        const std::size_t buf_length,
        ara::log::Logger& logger_);

    /// @brief Check if the grant which has been passed in the constructor is allowed
    ///
    /// @returns kQueryResultHasGrant is the grant is allowed. kQueryResultDoesNotHaveGrant
    ///         if the grant is not allowed. kQueryResultInvalidQuery if the grant could not
    ///         be parsed from the buffer.
    ara::iam::ifc::grantqueryclient::GrantQueryResult GetResult() const noexcept;

private:
    const ara::iam::internal::GrantStorage* grant_storage;  ///< Pointer to the storage of allowed grants
    ara::iam::ifc::grantqueryclient::GrantQueryResult result
        = ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultInvalidQuery;  ///< Result
};

}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_GRANT_CHECK_HELPER_H_
