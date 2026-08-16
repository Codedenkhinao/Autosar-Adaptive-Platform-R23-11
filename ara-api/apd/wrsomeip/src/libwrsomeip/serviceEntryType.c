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

#include <wrsomeip/serviceEntryType.h>
#include <stdlib.h> /* for dynamic memory management */
#include <errno.h>

/******************************************************************************
 *
 * serviceEntryNew - allocate new service entry
 *
 * This function is used to allocate and initialize a new service entry.
 *
 * RETURNS: pointer to the new service entry
 */

SERV_ENTRY* serviceEntryNew(void)
{
    return (SERV_ENTRY*)calloc(1, sizeof(SERV_ENTRY));
}

int errnoGet(void)
{
    return (errno);
}

/******************************************************************************
 *
 * serviceEntryTypeDelete - delete service entry
 *
 * This function is used to delete specified service entry.
 *
 * RETURNS: N/A
 */

void serviceEntryTypeDelete(SERV_ENTRY* pSe)
{
    free(pSe);
}

/******************************************************************************
 *
 * appClntNew - allocate new client
 *
 * This function is used to allocate and initialize a new client entry.
 *
 * RETURNS: pointer to the new service entry
 */

APP_CLNT* appClntNew(void)
{
    return (APP_CLNT*)calloc(1, sizeof(APP_CLNT));
}

/******************************************************************************
 *
 * appClntDelete - delete client
 *
 * This function is used to delete specified client entry.
 *
 * RETURNS: N/A
 */

void appClntDelete(APP_CLNT* pAppClnt)
{
    free(pAppClnt);
}

/******************************************************************************
 *
 * appSrvOffNew - allocate new application service offered entry
 *
 * This function is used to allocate and initialize a new service entry.
 *
 * RETURNS: pointer to the new service entry
 */

APP_SRV_OFF* appSrvOffNew(void)
{
    return (APP_SRV_OFF*)calloc(1, sizeof(APP_SRV_OFF));
}

/******************************************************************************
 *
 * appSrvOffDelete - delete application service offered entry
 *
 * This function is used to delete specified service entry.
 *
 * RETURNS: N/A
 */

void appSrvOffDelete(APP_SRV_OFF* pAs)
{
    if (pAs != NULL) {
        serviceEntryTypeDelete(pAs->pSe);
    }
    free(pAs);

    return;
}

/******************************************************************************
 *
 * appSrvRegNew - allocate new application service requested entry
 *
 * This function is used to allocate and initialize a new service entry.
 *
 * RETURNS: pointer to the new service entry
 */

APP_SRV_REG* appSrvRegNew(void)
{
    return (APP_SRV_REG*)calloc(1, sizeof(APP_SRV_REG));
}

/******************************************************************************
 *
 * appSrvRegDelete - delete application service requested entry
 *
 * This function is used to delete specified service entry.
 *
 * RETURNS: N/A
 */

void appSrvRegDelete(APP_SRV_REG* pAsr)
{
    if (pAsr != NULL) {
        serviceEntryTypeDelete(pAsr->pSe);
    }
    free(pAsr);

    return;
}
