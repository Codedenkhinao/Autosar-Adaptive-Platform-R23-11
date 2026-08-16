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

#ifndef ARA_EXEC_INTERNAL_LOGGER_H_
#define ARA_EXEC_INTERNAL_LOGGER_H_

#include "ara/log/logger.h"
#include "ara/core/string_view.h"

namespace ara
{
namespace exec
{
namespace internal
{

#ifdef TRACE_LEVEL
constexpr ara::log::LogLevel kLogLevel = static_cast<ara::log::LogLevel>(TRACE_LEVEL);
#else
constexpr ara::log::LogLevel kLogLevel = ara::log::LogLevel::kInfo;
#endif

constexpr ara::log::LogMode kLogMode = static_cast<ara::log::LogMode>(
    static_cast<uint8_t>(ara::log::LogMode::kConsole) | static_cast<uint8_t>(ara::log::LogMode::kRemote));

}  // namespace internal
}  // namespace exec
}  // namespace ara
#endif  // ARA_EXEC_INTERNAL_LOGGER_H_
