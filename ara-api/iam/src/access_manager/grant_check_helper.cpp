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

#include <boost/variant.hpp>
#include "ara/core/result.h"
#include "ara/iam/ifc/grant/grant_parser.h"
#include "grant_check_helper.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace
{
/// @brief Helper struct inheriting from boost::static_visitor
struct GrantVisitor : private boost::static_visitor<const ara::iam::ifc::grant::Grant&>
{
    /// @brief Helper method call ToString method from grant
    ///
    /// @param grant Grant
    /// @return grant
    inline const ara::iam::ifc::grant::Grant& operator()(const ara::iam::ifc::grant::Grant& grant) const
    {
        return grant;
    }
};

}  // namespace

GrantCheckHelper::GrantCheckHelper(const ara::iam::internal::GrantStorage* grant_storage_,
    const char* buf,
    const std::size_t buf_length,
    ara::log::Logger& logger_)
    : grant_storage(grant_storage_)
{
    // Parse the received data
    const ara::core::Result<ara::iam::ifc::grant::tGrantVariant> receivedGrant
        = ara::iam::ifc::grant::ParseGrant(buf, buf_length);

    if (!receivedGrant.HasValue()) {
        // In case of a not parsesable data reply with invalid query
        result = ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultInvalidQuery;
        logger_.LogError() << "AM: Invalid/Incorrent message received. Unable to parse data.";

    } else if (!grant_storage) {
        // No grant storage: Forbid every request
        result = ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultInvalidQuery;
        logger_.LogError() << "AM: No grant storage set. Grant \""
                           << boost::apply_visitor(GrantVisitor(), receivedGrant.Value()).ToString()
                           << "\" will not be allowed.";

    } else {
        const ara::iam::ifc::grant::Grant& grant = boost::apply_visitor(GrantVisitor(), receivedGrant.Value());

        if (grant_storage->HasGrant(grant)) {
            result = ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultHasGrant;
            if (logger_.IsEnabled(ara::log::LogLevel::kDebug)) {
                logger_.LogDebug() << "AM: Grant \"" << grant.ToString() << "\" -> Allowed";
            }
        } else {
            result = ara::iam::ifc::grantqueryclient::GrantQueryResult::kQueryResultDoesNotHaveGrant;
            if (logger_.IsEnabled(ara::log::LogLevel::kDebug)) {
                logger_.LogDebug() << "AM: Grant \"" << grant.ToString() << "\" -> Forbidden";
            }
        }
    }
}

ara::iam::ifc::grantqueryclient::GrantQueryResult GrantCheckHelper::GetResult() const noexcept
{
    return result;
}

}  // namespace internal
}  // namespace iam
}  // namespace ara
