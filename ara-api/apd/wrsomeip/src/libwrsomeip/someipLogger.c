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

/* includes */

#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <wrsomeip/someipLogger.h>
#ifndef SOMEIP_LOCAL_LOGGING_ONLY
#    include <dlt/dlt.h>
#endif

/* defines */

#define SOMEIP_APP_ID_LEN 5
#define SOMEIP_CTX_ID_LEN 5
#define DEBUG_MODE SOMEIP_DEBUG_MODE
#define MAX_LOG_MESSAGE_SIZE 1024 /* stack allocated ! */
#define APP_DESCR "WRSOMEIP app"
#define CTX_DESCR "WRSOMEIP ctx"
#define LOG_VERBOSE SOMEIP_LOG_VERBOSE
#define LOG_LEV_DEF SOMEIP_LOG_VERBOSE

/* globals */

static const char* convPrio2String[7] = {"OFF", "FATAL:", "ERROR:", "WARN:", "INFO:", "DEBUG:", "VERBOSE:"};

static char SOMEIP_APP_ID[SOMEIP_APP_ID_LEN] = {0};
static char CNTX_ID[SOMEIP_CTX_ID_LEN] = {0};

static DLT_DECLARE_CONTEXT(wrsomeipDltContext)

    /* forward declarations */

    /* static functions*/
    /****************************************************************************
     *
     * someip_vlogger - log message
     *
     * This routine logs messages.
     *
     * RETURNS: N/A
     *
     * ERRNO: N/A
     *
     */

    static void someip_vlogger(int priority, const char* message, va_list vaList)
{
    char tmpBuff[MAX_LOG_MESSAGE_SIZE];
    vsnprintf(tmpBuff, MAX_LOG_MESSAGE_SIZE, message, vaList);
    printf("%s:%s\n", convPrio2String[priority], tmpBuff);
}

/****************************************************************************
 *
 * someip_vlogger - log message
 *
 * This routine logs messages.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 */

static void someip_dlt_logger(int priority, const char* message, va_list vaList)
{
    char tmpBuff[MAX_LOG_MESSAGE_SIZE];
    tmpBuff[0] = 0;
    vsnprintf(tmpBuff, MAX_LOG_MESSAGE_SIZE, message, vaList);
    DLT_LOG(wrsomeipDltContext, priority, DLT_STRING(tmpBuff));
}

/****************************************************************************
 *
 * someip_logger_wrapper - log message wrapper
 *
 * This routine logs messages using either local logging facility or DLT.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 *
 * SEE ALSO: someip_vlogger()
 */

void someip_logger_wrapper(int priority, const char* message, ...)
{
    va_list vaList;
    va_start(vaList, message);
#ifndef SOMEIP_LOCAL_LOGGING_ONLY
    someip_dlt_logger(priority, message, vaList);
#else
    someip_vlogger(priority, message, vaList);
#endif
    va_end(vaList);
}

/****************************************************************************
 *
 * someipLoggerRegApp - logger register DLT application
 *
 * This routine is used to register application ID for DLT. Dlt log file path
 * is provided via json config.
 *
 * RETURNS: N/A
 */

void someipLoggerRegApp(uint32_t appId)
{
    SOMEIP_APP_ID[0] = '\0';
    snprintf(SOMEIP_APP_ID, SOMEIP_APP_ID_LEN, "%04X", appId);

#ifndef SOMEIP_LOCAL_LOGGING_ONLY
    DLT_REGISTER_APP(SOMEIP_APP_ID, APP_DESCR);
#endif
}

/****************************************************************************
 *
 * someipLoggerUnregApp - logger unregister DLT application
 *
 * This routine is used to unregister application ID from DLT.
 *
 * RETURNS: N/A
 */

void someipLoggerUnregApp(uint32_t appId)
{
#ifndef SOMEIP_LOCAL_LOGGING_ONLY
    DLT_UNREGISTER_APP();
#endif
}

/****************************************************************************
 *
 * someipLoggerRegCtx - logger register DLT context
 *
 * This routine is used to register context ID for DLT.
 *
 * RETURNS: N/A
 */

void someipLoggerRegCtx(uint32_t ctxId)
{
    snprintf(CNTX_ID, SOMEIP_CTX_ID_LEN, "%04X", ctxId);

#ifndef SOMEIP_LOCAL_LOGGING_ONLY
    DLT_REGISTER_CONTEXT(wrsomeipDltContext, CNTX_ID, CTX_DESCR);
#endif
}

/****************************************************************************
 *
 * someipLoggerUnregCtx - logger unregister DLT context
 *
 * This routine is used to unregister context ID from DLT.
 *
 * RETURNS: N/A
 */

void someipLoggerUnregCtx(uint32_t ctxId)
{
#ifndef SOMEIP_LOCAL_LOGGING_ONLY
    DLT_UNREGISTER_CONTEXT(wrsomeipDltContext);
#endif
}
