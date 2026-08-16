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

#ifndef ARA_TSYNC_TIME_VALIDATION_MEASUREMENT_TYPES_H_
#define ARA_TSYNC_TIME_VALIDATION_MEASUREMENT_TYPES_H_

#include "ara/tsync/timestamp.h"

#include <chrono>
#include <cstdint>

namespace ara
{
namespace tsync
{
/// @brief Structure with detailed data for validation of Time Master.
/// @uptrace{SWS_TS_00414, ff214dd40e982c0494dc3d9dfafce6b1dbffaccd}
struct TimeMasterMeasurementType final
{
    /// @brief egress timestamp of Sync frame in Global Time.
    /// @uptrace{SWS_TS_14140, c5e9a9d6ac9262ab6d8f52b3836ab311523e0ac6}
    Timestamp preciseOriginTimestamp;

    /// @brief egress timestamp of Sync frame.
    /// @uptrace{SWS_TS_14141, 3407bef50441c4d16c3b448013174517b942b603}
    std::uint64_t syncEgressTimestamp;

    /// @brief sequence Id of sent Ethernet frame.
    /// @uptrace{SWS_TS_14142, 2cd1d7d197b831c37d878906de8146688a22e28e}
    std::uint16_t sequenceId;
};

/// @brief Structure with detailed data for validation of the Time Slave.
/// @uptrace{SWS_TS_00415, bfb93bc7da4b3b40a03b3ae354b4f44ffd9d6fd7}
struct TimeSlaveMeasurementType final
{
    /// @brief preciseOriginTimestamp taken from the received Follow_Up frame.
    /// @uptrace{SWS_TS_14150, f241cfcdb77a6dfcbaf31797ff4fdb53554a066e}
    Timestamp preciseOriginTimestamp;

    /// @brief SyncLocal Time Tuple (Global Time part)
    /// @uptrace{SWS_TS_14151, d704b8e87c9403c76628a926a7c3a799d7982f9b}
    Timestamp referenceGlobalTimestamp;

    /// @brief ingress timestamp of Sync frame converted to Virtual Local Time.
    /// @uptrace{SWS_TS_14152, 12cd119afdf3b6d9e92976bfe9e634a40022bb3a}
    std::uint64_t syncIngressTimestamp;

    /// @brief correctionField taken from the received Follow_Up frame.
    /// @uptrace{SWS_TS_14153, 2b27eb0167ff1c2e6ec2de758a737f1afb64c4f7}
    std::int64_t correctionField;

    /// @brief SyncLocal Time Tuple (Virtual Local Time part).
    /// @uptrace{SWS_TS_14154, 9a22398f47d4936b4ac41801f57605a40c396f41}
    std::uint64_t referenceLocalTimestamp;

    /// @brief currently valid pDelay value.
    /// @uptrace{SWS_TS_14155, 022d2dc8f41485d307694c6fce7b8ef251c9fa04}
    std::uint32_t pDelay;

    /// @brief sequence Id of received Sync frame.
    /// @uptrace{SWS_TS_14156, 8e7e0df77ac622b3cff5a4a5227cd1233669df8a}
    std::uint16_t sequenceId;
};
}  // namespace tsync
}  // namespace ara

#endif  // ARA_TSYNC_TIME_VALIDATION_MEASUREMENT_TYPES_H_
