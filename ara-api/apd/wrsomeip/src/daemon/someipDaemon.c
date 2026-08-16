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

/*
DESCRIPTION

This module is the implementation of the SOME/IP daemon that is handling
protocol specific activities.
It is responsible for initializing SOME/IP message router manager and start
router manager daemon.

INCLUDE FILES:
*/

/* includes */

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <wrsomeip/wrsomeip.h>
#include <wrsomeip/routerManager.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipConfiguration.h>
#ifndef SOMEIP_LOCAL_LOGGING_ONLY
#    include <dlt/dlt.h>
#endif

/* defines */

#ifdef SOMEIP_DM_DBG_ON

#    define SOMEIP_DBG_INIT 0x00000001
#    define SOMEIP_DBG_RUN 0x00000002
#    define SOMEIP_DBG_CFG 0x00000004
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t someipdDbgMask = SOMEIP_DBG_INIT | SOMEIP_DBG_RUN | SOMEIP_DBG_CFG | SOMEIP_DBG_OFF;

#    define SOMEIP_DBG(mask, ...)                                 \
        if ((someipdDbgMask & mask) != SOMEIP_DBG_OFF) {          \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__); \
        }
#else
#    define SOMEIP_DBG(mask, ...)
#endif /* SOMEIP_DM_DBG_ON */

#define HEARTBEAT_INTERVAL 50 /* 5 seconds */
#define RUNNING 1 /* daemon is running */
#define SHUTDOWN 0 /* daemon is not running */
#define TIME_NSEC 100000000
#define TIME_SEC 0

/* globals */

static volatile sig_atomic_t daemonState = RUNNING;

/* forward declarations */

LOCAL void someipd_heartBeat(void);
LOCAL void RegisterSignalHandler(void);
LOCAL void HandlePosixSignal(int32_t sigNum);

/*******************************************************************************
 *
 * main - entry point to the daemon
 *
 * This is the entry point into the SOME/IP daemon. It creates and initializes
 * the router manager and spawns the router manager as a background task.
 * Then it remains in a endless loop.
 *
 * RETURNS:
 * - OK - daemon finished
 * - ERROR - router manager daemon can not be started
 *
 * SEE ALSO: someipd_heartBeat(), routerManagerStart()
 */

int main(int argc, /* number of arguments */
    char* argv[] /* array of arguments */
)
{
    STATUS rc;
    ROUTER_MANAGER* pRm;

    (void)argc;
    (void)argv;

    RegisterSignalHandler();

    pRm = routerManagerNew();
    if (pRm == NULL) {
        SOMEIP_DBG(SOMEIP_DBG_CFG, "Error instantiating router manager");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_CFG, "Starting up - router manager initialization");

    if (routerManagerCreate(pRm) != OK) {
        SOMEIP_DBG(SOMEIP_DBG_CFG, "Error creating router manager");

        routerManagerDelete(pRm);
        return ERROR;
    }

    rc = routerManagerStart(pRm);
    if (rc != OK) {
        SOMEIP_DBG(SOMEIP_DBG_CFG, "Error starting router manager");
        routerManagerDelete(pRm);
        return ERROR;
    }

    while (daemonState == RUNNING) {
        someipd_heartBeat();
    }

    routerManagerDelete(pRm);

    return OK;
}

/****************************************************************************
 *
 * someipd_heartBeat - heart beat function
 *
 * This is routine is used to perform cyclic activities of the daemon.
 *
 * RETURNS: N/A
 *
 * SEE ALSO:
 */

LOCAL void someipd_heartBeat(void)
{
    int sendHeartBeatCounter = 0;

    while (sendHeartBeatCounter < HEARTBEAT_INTERVAL) {
        struct timespec ntp;
        ntp.tv_sec = TIME_SEC;
        ntp.tv_nsec = TIME_NSEC;

        (void)nanosleep(&ntp, NULL);

        sendHeartBeatCounter++;
    }
    SOMEIP_DBG(SOMEIP_DBG_RUN, "Still alive - WRSOMEIP V1.0.0");
}

/****************************************************************************
 *
 * HandlePosixSignal
 *
 * Handle a POSIX signal from the OS.
 *
 * RETURNS: N/A
 */

LOCAL void HandlePosixSignal(int32_t sigNum)
{
    (void)sigNum;

    daemonState = SHUTDOWN;
}

/****************************************************************************
 *
 * RegisterSignalHandler
 *
 * Register handler for POSIX signals from the OS.
 *
 * RETURNS: N/A
 */

LOCAL void RegisterSignalHandler(void)
{
    struct sigaction act;

    memset(&act, '\0', sizeof(act));
    act.sa_handler = &HandlePosixSignal;

    /*
     * Decide if we should capture other signals too
     * like SIGTERM, SIGHUP or SIGABRT
     *
     */

    sigaction(SIGUSR1, &act, NULL);
}
