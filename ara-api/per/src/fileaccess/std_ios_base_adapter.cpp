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

#include "std_ios_base_adapter.h"
#include "ara/core/abort.h"

namespace ara
{
namespace per
{
namespace helper
{
namespace ios_base_adapter
{

std::ios_base::seekdir ToSeekdir(Origin const& seekDir)
{
    switch (seekDir) {
    case Origin::kBeginning:
        return std::ios_base::beg;
    case Origin::kEnd:
        return std::ios_base::end;
    case Origin::kCurrent:
        return std::ios_base::cur;
    default:
        ara::core::Abort("Invalid position");
    }

    // suppress compiler warning 'control reaches end of non-void function'
    return std::ios_base::seekdir();
}

std::ios_base::openmode ConvertOpenmode(OpenMode const& openmode)
{
    switch (openmode) {
    case OpenMode::kAppend:
        return std::ios_base::app;
    case OpenMode::kBinary:
        return std::ios_base::binary;
    case OpenMode::kTruncate:
        return std::ios_base::trunc;
    case OpenMode::kAtTheEnd:
        return std::ios_base::ate;
    case OpenMode::kAtTheBeginning:
    case OpenMode::kText:
        return std::ios_base::openmode(0);
    default:
        ara::core::Abort("Invalid openmode");
    }

    // suppress compiler warning 'control reaches end of non-void function'
    return std::ios_base::openmode(0);
}

std::ios_base::openmode ToOpenmode(OpenMode const& openmode)
{
    std::ios_base::openmode stdom = std::ios_base::openmode(0);
    static const ara::core::Array<OpenMode, 6> modes{{OpenMode::kAtTheBeginning,
        OpenMode::kAtTheEnd,
        OpenMode::kTruncate,
        OpenMode::kAppend,
        OpenMode::kText,
        OpenMode::kBinary}};
    for (auto const m : modes) {
        auto combined_mode = m & openmode;
        if (0 != static_cast<std::uint8_t>(combined_mode)) {
            stdom |= ConvertOpenmode(m);
        }
    }
    return stdom;
}

}  // namespace ios_base_adapter
}  // namespace helper
}  // namespace per
}  // namespace ara
