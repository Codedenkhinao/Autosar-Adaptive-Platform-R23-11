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

#ifndef ARA_PER_FILE_REDUNDANCY_H_
#define ARA_PER_FILE_REDUNDANCY_H_

#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/per/file_storage.h"

namespace ara
{
namespace per
{
namespace utils
{
///
/// @uptrace{SWS_PER_00319, 2a0fc4c4ad0a21f420dd57b2a7c6486ee73abae8}
ara::core::Result<void> CreateNCopies(const ara::core::InstanceSpecifier& storage, ara::core::StringView filename);
ara::core::Result<std::uint32_t> CheckMOutOfNCopies(const ara::core::InstanceSpecifier& storage,
    ara::core::StringView filename);
ara::core::Vector<std::int32_t> CountEqualRedundantFiles(const ara::core::InstanceSpecifier& storage,
    ara::core::StringView filename);
bool isRedundantFileName(ara::core::StringView filename);
bool isPadFileName(ara::core::StringView filename);
ara::core::Result<ara::core::Vector<ara::core::String>> getRedundantFilesName(
    const ara::core::InstanceSpecifier& storage,
    ara::core::StringView filename);

}  // namespace utils
}  // namespace per
}  // namespace ara

#endif
