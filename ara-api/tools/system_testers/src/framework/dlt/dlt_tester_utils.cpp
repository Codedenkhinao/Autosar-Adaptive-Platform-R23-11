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

/**
 * \brief   Helper functions for testing the logging services
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup DltTester
 */

#include "dlt_tester_utils.h"

#include <iostream>

#include "dlt_message_wrapper.h"
#include "dlt_tester.h"
#include "tester_utils.h"

using APD::SYSTEMTEST::FRAMEWORK::DLT::LogLevel;

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DLT
{

bool DltTesterUtils::checkTimestamps(std::list<DltMessageWrapper> messageList,
    const uint32_t minTimeDiff,
    const uint32_t maxTimeDiff)
{
    uint32_t lastTimestamp = 0u;
    int32_t timeBetweenLogMessages = 0;
    bool rv = true;

    for (DltMessageWrapper m : messageList) {
        if (0 != lastTimestamp) {
            timeBetweenLogMessages = m.GetEcuTimestamp() - lastTimestamp;
            if ((minTimeDiff > timeBetweenLogMessages) || (maxTimeDiff < timeBetweenLogMessages)) {
                T_UTILS_PRINT("Time difference between two log messages exceeds limits!");
                T_UTILS_PRINT("Time elapsed after last log message: " << std::to_string(timeBetweenLogMessages));
                rv = false;
            }
        }
        lastTimestamp = m.GetEcuTimestamp();
    }

    return rv;
}

bool DltTesterUtils::checkNumberOfMessages(std::list<DltMessageWrapper> messageList,
    const uint16_t min,
    const uint16_t max)
{
    if ((min > messageList.size()) || (max < messageList.size())) {
        T_UTILS_PRINT("Unexpected number of log messages!");
        return false;
    } else {
        return true;
    }
}

} /* namespace DLT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
