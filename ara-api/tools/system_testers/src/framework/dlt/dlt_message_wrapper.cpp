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
 * \brief   Wrapper for DLT log messages
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup LoggingTester
 */

#include <dlt_message_wrapper.h>

#include <string.h>

#include <iostream>
#include <vector>

#include "tester_utils.h"

namespace
{
/** Maps a log level to a string description of the corresponding level */
const std::vector<std::string> logLevelMapping
    = {"", "fatal", "error", "warn", "info", "debug", "verbose", "", "", "", "", "", "", "", "", ""};
/** String used for message properties which are not set */
constexpr auto stringUninitialized = "----";
}  // namespace

namespace APD
{
namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DLT
{

DltMessageWrapper::DltMessageWrapper()
    : text(stringUninitialized)
    , logLevel(0u)
    , logLevelString(stringUninitialized)
    , ecuTimestamp(0u)
    , ecuId(stringUninitialized)
    , applicationId(stringUninitialized)
    , contextId(stringUninitialized)
{ }

DltMessageWrapper::DltMessageWrapper(DltMessage* message)
{
    // text string of log message
    char charArray[DLT_RECEIVE_TEXTBUFSIZE];
    dlt_message_payload(message, charArray, DLT_RECEIVE_TEXTBUFSIZE, DLT_OUTPUT_ASCII, 0);
    text = std::string(charArray);

    // loglevel of log message
    logLevel = DLT_GET_MSIN_MTIN(message->extendedheader->msin);
    logLevelString = std::string(logLevelMapping[logLevel]);

    // timestamp
    if (DLT_IS_HTYP_WTMS(message->standardheader->htyp)) {
        ecuTimestamp = message->headerextra.tmsp;
    } else {
        ecuTimestamp = 0u;
    }

    // ECU-ID
    if (DLT_IS_HTYP_WEID(message->standardheader->htyp)) {
        ecuId = ConvertDltId(message->headerextra.ecu);
    } else {
        ecuId = stringUninitialized;
    }

    // Application ID
    if ((DLT_IS_HTYP_UEH(message->standardheader->htyp)) && (message->extendedheader->apid[0] != 0)) {
        applicationId = ConvertDltId(message->extendedheader->apid);
    } else {
        applicationId = stringUninitialized;
    }

    // Context ID
    if ((DLT_IS_HTYP_UEH(message->standardheader->htyp)) && (message->extendedheader->ctid[0] != 0)) {
        contextId = ConvertDltId(message->extendedheader->ctid);
    } else {
        contextId = stringUninitialized;
    }
}

std::string DltMessageWrapper::ConvertDltId(const char* id)
{
    uint8_t idLength;
    char text[DLT_ID_SIZE];

    if (strlen(id) <= DLT_ID_SIZE) {
        idLength = strlen(id);
    } else {
        idLength = DLT_ID_SIZE;
    }

    for (uint8_t i = 0u; i < idLength; i++) {
        text[i] = id[i];
    }
    text[idLength] = 0u;

    return std::string(text);
}

std::string DltMessageWrapper::GetText()
{
    return text;
}

uint8_t DltMessageWrapper::GetLogLevel()
{
    return logLevel;
}

std::string DltMessageWrapper::GetLogLevelString()
{
    return logLevelString;
}

uint32_t DltMessageWrapper::GetEcuTimestamp()
{
    return ecuTimestamp;
}

std::string DltMessageWrapper::GetEcuId()
{
    return ecuId;
}

std::string DltMessageWrapper::GetApplicationId()
{
    return applicationId;
}

std::string DltMessageWrapper::GetContextId()
{
    return contextId;
}

std::string DltMessageWrapper::GetMessageString()
{
    return ("ECU: " + ecuId + " - " + "APP: " + applicationId + " - " + "CONTEXT: " + contextId + " - "
        + "TIME: " + std::to_string(ecuTimestamp) + " - " + "LEVEL: " + std::to_string(logLevel) + " " + logLevelString
        + " - " + "TEXT: " + text);
}

} /* namespace DLT */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
} /* namespace APD */
