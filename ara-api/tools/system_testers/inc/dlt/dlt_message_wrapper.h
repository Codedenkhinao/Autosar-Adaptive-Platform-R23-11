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
 * \brief   Wrapper for DLT log message objects
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup DltTester
 */

#ifndef INC_DLT_DLTMESSAGEWRAPPER_H_
#define INC_DLT_DLTMESSAGEWRAPPER_H_

#include <string>

#include "dlt/dlt_common.h"

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DLT
{

/** Buffer size for payload of received DLT messages */
static constexpr uint16_t DLT_RECEIVE_TEXTBUFSIZE = 10024u;

/**
 * Wrapper class for Dlt log messages
 * */
class DltMessageWrapper
{
private:
    /* Private object data ------------------------------------------*/
    /** Payload of the log message */
    std::string text;
    /** Log level as string */
    std::string logLevelString;
    /** Log level as int */
    uint8_t logLevel;
    /** Timestamp of the log message on the ECU when message was created */
    uint32_t ecuTimestamp;
    /** ID of the ECU the log message was created on */
    std::string ecuId;
    /** Application ID of the log message */
    std::string applicationId;
    /** Context ID of the log message */
    std::string contextId;

    /* Private function declarations --------------------------------*/
    /** Helper function to extract an ID as string from the DLT header char array
     * from an DltMessage object
     *
     * \param[in]       id        char array which contains ID
     *
     * \return          string    ID as string
     */
    static std::string ConvertDltId(const char* id);

public:
    /* Public object data -------------------------------------------*/

    /* Public function declarations ---------------------------------*/
    /** Constructor
     *
     * \return          none
     */
    DltMessageWrapper();

    /** Explicit conversion constructor which creates a DltMessageWrapper object
     * from an DltMessage object
     *
     * \param[in,out]   dltMessage        DltMessage to wrap
     *
     * \return          none
     */
    explicit DltMessageWrapper(DltMessage* dltMessage);

    /** Gets the payload of a log message as ASCII string.
     *
     * \return          string            payload of the log message
     */
    std::string GetText();

    /** Gets the log level of a log message as string.
     *
     * \return          string            log level
     */
    std::string GetLogLevelString();

    /** Gets the log level of a log message as int.
     *
     * \return          uint8_t           log level
     */
    uint8_t GetLogLevel();

    /** Gets the timestamp of the log message on the ECU when message was created
     *
     * \return          uint32_t          timestamp
     */
    uint32_t GetEcuTimestamp();

    /** Gets the ID of the ECU the log message was created on
     *
     * \return          string            ECU ID
     */
    std::string GetEcuId();

    /** Gets the application ID of the log message
     *
     * \return          string            application ID
     */
    std::string GetApplicationId();

    /** Gets the context ID of the log message
     *
     * \return          string            context ID
     */
    std::string GetContextId();

    /** Gets a string with all properties of the log message for debug output
     *
     * \return          string            properties of the instance
     */
    std::string GetMessageString();
};

} /* namespace DLT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* INC_DLT_DLTMESSAGEWRAPPER_H_ */
