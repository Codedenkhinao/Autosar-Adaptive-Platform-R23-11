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

#include "basic_file_stream.h"
#include "compare_versions.h"
#include "ara/per/per_error_domain.h"

#include "ara/core/string.h"

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;

namespace ara
{
namespace per
{
namespace utils
{

Result<std::int32_t> CompareVersions(StringView execVersion, StringView storedExecVersion)
{
    // versionnum stores each numeric
    // part of version
    std::int32_t versionnum1 = 0;
    std::int32_t versionnum2 = 0;

    // loop untill both string are
    // processed
    for (std::uint32_t i = 0, j = 0; (i < execVersion.length() || j < storedExecVersion.length());) {
        // storing numeric part of
        // version 1 in versionnum1
        while (i < execVersion.length() && execVersion[i] != '.') {
            versionnum1 = versionnum1 * 10 + (execVersion[i] - '0');
            i++;
        }

        // storing numeric part of
        // version 2 in versionnum2
        while (j < storedExecVersion.length() && storedExecVersion[j] != '.') {
            versionnum2 = versionnum2 * 10 + (storedExecVersion[j] - '0');
            j++;
        }

        if (versionnum1 > versionnum2)
            return ara::core::Result<std::int32_t>::FromValue(1);
        if (versionnum2 > versionnum1)
            return ara::core::Result<std::int32_t>::FromValue(-1);

        // if equal, reset variables and
        // go for next numeric part
        versionnum1 = versionnum2 = 0;
        i++;
        j++;
    }
    return ara::core::Result<std::int32_t>::FromValue(0);
}
}  // namespace utils
}  // namespace per
}  // namespace ara
