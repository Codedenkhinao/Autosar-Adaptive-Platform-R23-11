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

#include <stdlib.h> /* for dynamic memory management */
#include <string.h>
#include <stdio.h>
#include <wrsomeip/localClientEndpoint.h>
#include <wrsomeip/someipLogger.h>
#include <mqueue.h>

/******************************************************************************
 *
 * localClientEndpointNew - allocate new local client endpoint
 *
 * This routine allocates and initializes a new endpoint for local client.
 *
 * RETURNS: pointer to the new endpoint
 */

LCL_CLNT_EPOINT* localClientEndpointNew()
{
    LCL_CLNT_EPOINT* pLclClntEndp;

    pLclClntEndp = calloc(1, sizeof(LCL_CLNT_EPOINT));

    if (pLclClntEndp != NULL) {
        pLclClntEndp->mqd = ERROR;
    }

    return pLclClntEndp;
}

/******************************************************************************
 *
 * localClientEndpointDelete - delete local client endpoint
 *
 * This routine cleans up the existing endpoint and frees allocated memory.
 *
 * RETURNS: N/A
 */

void localClientEndpointDelete(LCL_CLNT_EPOINT* pLclClntEndp)
{
    int ret;
    if (pLclClntEndp == NULL) {
        return;
    }
    ret = mq_close(pLclClntEndp->mqd);
    if (ret == ERROR) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - can not close message queue descriptor, "
            "return: %d, errno %d",
            ret,
            errnoGet());
    }
    free(pLclClntEndp);
    return;
}

/******************************************************************************
 *
 * localClientEndpointCreate - create local client endpoint
 *
 * This routine initializes the local client endpoint file descriptor.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not open file descriptor
 *  - (OK) - operation succeeded
 */

STATUS localClientEndpointCreate(LCL_CLNT_EPOINT* pLclClntEndp)
{
    char queueName[SOMEIP_MQ_NAME_LEN];
    struct mq_attr attrib;

    if (pLclClntEndp == NULL) {
        return ERROR;
    }

    attrib.mq_flags = 0;
    attrib.mq_maxmsg = SOMEIP_MAX_MSG_NR;
    attrib.mq_msgsize = SOMEIP_MAX_LOC_MSG_SIZE;

    (void)snprintf(queueName, SOMEIP_MQ_NAME_LEN, SOMEIP_MQ_NAME_PAT_CLNT, pLclClntEndp->id);

    pLclClntEndp->mqd = mq_open((char*)queueName, O_WRONLY | O_CREAT, SOMEIP_FIFO_PERMISSIONS, &attrib);

    if (pLclClntEndp->mqd == ERROR) {
        int errNo = errnoGet();
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to open client message queue %s for write only !"
            "errno: %d",
            queueName,
            errNo);
        return ERROR;
    }

    SOMEIP_LOG(
        SOMEIP_LOG_INFO, "Successfully opened message queue %s for write only, fd: %d", queueName, pLclClntEndp->mqd);

    return OK;
}

/******************************************************************************
 *
 * localClientEndpointSend - send data on local client endpoint
 *
 * This routine sends on local file descriptor the server.
 *
 * RETURNS: N/A
 */

STATUS localClientEndpointSend(LCL_CLNT_EPOINT* pLclClntEndp, uint8_t* pData, uint32_t length)
{
    if (pLclClntEndp != NULL) {
        if (mq_send(pLclClntEndp->mqd, (const void*)pData, (size_t)length, MQ_PRIO_MAX - 1) == -1) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send data of length %d on file descriptor %d,"
                " errno %d!",
                length,
                pLclClntEndp->mqd,
                errnoGet());
            return ERROR;
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Local client end point is not created yet or is deleted!");
        return ERROR;
    }
    return OK;
}
