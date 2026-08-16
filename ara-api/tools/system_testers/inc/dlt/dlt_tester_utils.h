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

#ifndef INC_DLT_DLTTESTERUTILS_H_
#define INC_DLT_DLTTESTERUTILS_H_

#include <list>

#include "dlt_message_wrapper.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DLT
{

/**
 * Helper functions for testing the logging services
 */
class DltTesterUtils
{
private:
    /* Private object data ------------------------------------------*/
    /* Private function declarations --------------------------------*/

public:
    /* Public object data -------------------------------------------*/
    /* Public function declarations ---------------------------------*/

    /** Checks differences in timestamps of consecutive messages in a given message list
     *
     * \param[in]       messageList     List of messages
     * \param[in]       minTimeDiff     Minimum time interval between two messages
     * \param[in]       maxTimeDiff     Maximum time interval between two messages
     *
     * \return          bool
     * \retval          true            all timestamps ok
     * \retval          false           at least one timestamp exceeds given limits
     */
    static bool checkTimestamps(std::list<DltMessageWrapper> messageList,
        const uint32_t minTimeDiff,
        const uint32_t maxTimeDiff);

    /** Checks the number of messages in a given list
     *
     * \param[in]       messageList     List of messages
     * \param[in]       min             Minimum number of messages
     * \param[in]       max             Maximum number of messages
     *
     * \return          bool
     * \retval          true            number of messages within given range
     * \retval          false           number of messages not within given range
     */
    static bool checkNumberOfMessages(std::list<DltMessageWrapper> messageList, const uint16_t min, const uint16_t max);
};

} /* namespace DLT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* INC_DLT_DLTTESTERUTILS_H_ */
