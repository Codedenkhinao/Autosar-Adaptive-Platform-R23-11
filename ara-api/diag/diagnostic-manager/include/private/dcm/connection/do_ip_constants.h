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
/// @brief Common place for DoIp constants and helper methods as defined in ISO 13400-2:2012

#ifndef ARA_DIAG_DCM_CONNECTION_DO_IP_CONSTANTS_H_
#define ARA_DIAG_DCM_CONNECTION_DO_IP_CONSTANTS_H_

#include <memory>
#include <cstdint>

#include "common/timer.h"
#include "impl_type_bytearray.h"
#include "apd/rng/random_number_generator.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{
namespace doip
{

/// @brief Further action codes for GID as of table 20 of ISO 13400-2:2012
enum class GIDFurtherActions : std::uint8_t
{
    kNone = 0x00,
    kRoutingActivationRequired = 0x10
};

/// @brief Sync status of GID/VIN as of table 20 of ISO 13400-2:2012
enum class GIDSyncStatus : std::uint8_t
{
    kSynced = 0x00,
    kIncomplete = 0x10
};

/// @brief Default as of table 40 of ISO 13400-2:2012
const ByteArray kDefaultEntityIdentification(6, 0x00);

/// @brief Default as of table 40 of ISO 13400-2:2012
const ByteArray kDefaultGroupIdentification(6, 0x00);

/// @brief Default as of table 40 of ISO 13400-2:2012
const ByteArray kDefaultVehicleIdentificationNumber(17, 0x00);

/// @brief Number of repeated Vehicle Announcement Messages as of table 38 of ISO 13400-2:2012
constexpr uint8_t kAnnounceNum = 3u;

/// @brief Time interval of repeated Vehicle Announcement Messages as of table 38 of ISO 13400-2:2012
constexpr uint16_t kAnnounceInterval = 500u;

/// @brief Random wait time generator for DoIpAnnounceWait()
const std::unique_ptr<apd::rng::RandomNumberGenerator> kDoIpAnnounceWaitGenerator
    = std::make_unique<apd::rng::RandomNumberGenerator>(0, kAnnounceInterval);

/// @brief Timeout for the TCP Alive Check as of table 38 of ISO 13400-2:2012
const ara::diag::common::Timer::Clock::duration kTcpAliveCheckTimeout{std::chrono::milliseconds(500)};

/// @brief Calculates a random wait time from [0,500] as specified in ISO 13400-2:2012. Table 38
///
/// @return The wait time. Note: this shall be interpreted as milliseconds, as specified in the ISO standard!
int DoIpAnnounceWait();

}  // namespace doip
}  // namespace connection
}  // namespace dcm
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DCM_CONNECTION_DO_IP_CONSTANTS_H_
