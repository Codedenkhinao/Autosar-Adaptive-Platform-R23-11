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

#ifndef ARA_TSYNC_PTP_CONFIG_H
#define ARA_TSYNC_PTP_CONFIG_H

#include "ara/core/string.h"

namespace ara
{
namespace tsync
{
namespace ptp
{
///@brief Struct containing configuration paramters for the PTP class
///
/// @uptrace{PRS_TS_00016}
/// @uptrace{PRS_TS_00003}
struct PtpConfiguration
{
    bool ptpMaster;  // True -> PTP Master and False -> PTP Slave
    ara::core::String networkInterface;  // Specifies the network interface for PTP Transmission/Reception
    float globalTimeTxPeriod;  // PTP SYNC and FOLLOW_UP interval (LogSyncInterval) in seconds
    float globalTimePropagationDelay;  // PTP static propagation delay in seconds
    bool messageCompliance;  // True -> IEEE Format and False -> AUTOSAR Format
    bool hardwareTimestamping;  // True -> HW timestamping (if the device driver supports) and False -> SW timestamping
                                // (default option)
    bool precisionMeasurement;  // True -> time precision measurement logging ON
    ara::core::String instanceSpecifier;
};

} /* namespace ptp */
} /* namespace tsync */
} /* namespace ara */

#endif
