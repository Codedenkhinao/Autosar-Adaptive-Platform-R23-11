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

#include "ara/iam/ifc/grant/grant_parser.h"

namespace ara
{
namespace iam
{
namespace ifc
{
namespace grant
{
namespace
{
template <typename T>
ara::core::Result<tGrantVariant> ParseInternal(const char* buf, const std::size_t buf_length)
{
    using res = ara::core::Result<tGrantVariant>;
    ara::core::Result<T> resParse = T::SerializeRead(buf, buf_length);
    if (!resParse.HasValue()) {
        return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
    }
    return res::FromValue(std::move(resParse.Value()));
}
}  // namespace

ara::core::Result<tGrantVariant> ParseGrant(const char* buf, const std::size_t buf_length)
{
    using res = ara::core::Result<tGrantVariant>;
    const ara::core::Result<ara::iam::ifc::grant::EGrantType> resGrantType = Grant::ParseGrantType(buf, buf_length);

    if (resGrantType.HasValue()) {
        switch (resGrantType.Value()) {
        case ara::iam::ifc::grant::EGrantType::kGrantDemoFC:
            return ParseInternal<ara::iam::ifc::grant::GrantDemoFC>(buf, buf_length);
        default:
            static_assert(static_cast<std::underlying_type<ara::iam::ifc::grant::EGrantType>::type>(
                              ara::iam::ifc::grant::EGrantType::kGrantCount)
                    == 1,
                "Switch needs to be extended to additional grants");
            break;
        }
    }
    return res::FromError(ara::iam::ifc::grant::GrantSerializationErrc::kError);
}

static_assert(static_cast<std::underlying_type<ara::iam::ifc::grant::EGrantType>::type>(
                  ara::iam::ifc::grant::EGrantType::kGrantCount)
        == 1,
    "Type specialized implementation for new additional grant needed");

}  // namespace grant
}  // namespace ifc
}  // namespace iam
}  // namespace ara
