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
/// This file contains a collection of common helper methods that are used in
/// different parts of the code for convenience.

#ifndef ARA_UCM_PKGMGR_HELPER_H_
#define ARA_UCM_PKGMGR_HELPER_H_

#include "ara/core/string.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{
namespace helper
{

/// @brief Creates a simple error message.
///
/// The error message has the format
/// baseMessage + "\nReason: " + reason
///
/// @param baseMessage The core error message
/// @param reason The reason for the error
///
/// @returns The constructed error message
inline ara::core::String CreateErrorMessage(ara::core::StringView baseMessage, ara::core::StringView reason)
{
    std::stringstream stream;
    stream << baseMessage;
    stream << "\nReason: ";
    stream << reason;
    return stream.str();
}

}  // namespace helper
}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_HELPER_H_
