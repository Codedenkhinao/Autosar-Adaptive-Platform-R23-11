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

#include <pthread.h>
#include <stdlib.h> /* for dynamic memory management */
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <time.h>
#include <assert.h>

#include <wrsomeip/osal.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/localServerEndpoint.h>
#include <wrsomeip/someipMessage.h>
#include <wrsomeip/someipUtil.h>

/* forward declarations */

LOCAL mqd_t localServerEndpointGetClntFd(LCL_SRV_EPOINT* pLclSrvEndp);

/******************************************************************************
 *
 * localServerEndpointNew - allocate new local server endpoint
 *
 * This routine allocates and initializes a new endpoint for local server.
 *
 * RETURNS: pointer to the new endpoint
 */

LCL_SRV_EPOINT* localServerEndpointNew()
{
    LCL_SRV_EPOINT* pLclSrvEndp;

    pLclSrvEndp = calloc(1, sizeof(LCL_SRV_EPOINT));

    if (pLclSrvEndp != NULL) {
        pLclSrvEndp->mqd = -1;
        SLIST_INIT(&pLclSrvEndp->clntLst);
    }
    return pLclSrvEndp;
}

/******************************************************************************
 *
 * localServerEndpointDelete - delete local server endpoint
 *
 * This routine cleans up the existing endpoint and frees allocated memory.
 *
 * RETURNS: N/A
 */

void localServerEndpointDelete(LCL_SRV_EPOINT* pLclSrvEndp)
{

    if (pLclSrvEndp == NULL) {
        return;
    }

    /* close channels to all clients */

    while (!SLIST_EMPTY(&(pLclSrvEndp->clntLst))) {
        LCL_SRV_EP_CLNT_NODE* pCn;
        pCn = SLIST_FIRST(&(pLclSrvEndp->clntLst));
        (void)mq_close(pCn->info.mqd);
        SLIST_REMOVE_HEAD(&(pLclSrvEndp->clntLst), node);
        free(pCn);
    }

    if (pLclSrvEndp->mqd != ERROR) {
        int ret = mq_close(pLclSrvEndp->mqd);
        if (ret == ERROR) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "SOME-IP - can not close message queue descriptor, "
                "return: %d, errno %d",
                ret,
                errnoGet());
        }
    }
    free(pLclSrvEndp);

    return;
}

/******************************************************************************
 *
 * localServerEndpointCreate - create local server endpoint
 *
 * This routine initializes the local server endpoint file descriptor.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not open file descriptor
 *  - (OK) - operation succeeded
 */

STATUS localServerEndpointCreate(LCL_SRV_EPOINT* pLclSrvEndp)
{
    char queueName[SOMEIP_MQ_NAME_LEN];
    struct mq_attr attrib;

    attrib.mq_flags = 0;
    attrib.mq_maxmsg = SOMEIP_MAX_MSG_NR;
    attrib.mq_msgsize = SOMEIP_MAX_LOC_MSG_SIZE;

    (void)snprintf(queueName, SOMEIP_MQ_NAME_LEN, SOMEIP_MQ_NAME_PAT_CLNT, pLclSrvEndp->id);

    pLclSrvEndp->mqd = mq_open((char*)queueName, O_RDONLY | O_CREAT, SOMEIP_FIFO_PERMISSIONS, &attrib);

    if (pLclSrvEndp->mqd == ERROR) {
        int errNo = errnoGet();
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to open server message queue %s for read only! "
            "errno %d",
            queueName,
            errNo);
        return ERROR;
    }

    pLclSrvEndp->rcvRunning = TRUE;

    SOMEIP_LOG(
        SOMEIP_LOG_INFO, "Successfully opened message queue %s for read only, fd: %d", queueName, pLclSrvEndp->mqd);

    return OK;
}

/******************************************************************************
 *
 * localServerEndpointListen - listen on server end point
 *
 * This routine tries to read on file descriptor. In case some data is received
 * it will be passed to the configured callback routine.
 *
 * RETURNS: N/A
 */

void localServerEndpointListen(LCL_SRV_EPOINT* pLclSrvEndp)
{
    uint8_t* pBuf;
    SOMEIP_HEADER* msgHeader;

    pBuf = malloc(SOMEIP_MAX_LOC_MSG_SIZE);

    if (pBuf == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "localServerEndPoint: could not malloc buffer");
        return;
    }

    while (pLclSrvEndp->rcvRunning) {
        memset(pBuf, '\0', SOMEIP_MAX_LOC_MSG_SIZE);
        ssize_t len;

        struct timespec ntp;
        (void)clock_gettime(CLOCK_REALTIME, &ntp);
        int ret = timespec_add_ms(&ntp, SOMEIP_MQ_COMMUNICATION_TIMEOUT_NS / (1000 * 1000));
        assert(ret != -1);

        len = mq_timedreceive(pLclSrvEndp->mqd, (char*)pBuf, SOMEIP_MAX_LOC_MSG_SIZE, NULL, &ntp);
        if (len != -1) /* there is data to process */
        {

            /* TODO: investigate why sometimes len returns 0 */

            /* Get the Client ID from the message */

            if (len < (ssize_t)sizeof(SOMEIP_HEADER)) {
                SOMEIP_LOG(SOMEIP_LOG_WARN, "localServerEndPoint: to few received data");
                continue;
            }

            msgHeader = (SOMEIP_HEADER*)pBuf;
            pLclSrvEndp->destId = msgHeader->client;

            pLclSrvEndp->pCbkRtn(pLclSrvEndp->pItsApp, pBuf, (uint32_t)len);
        } else {
            int errNo = errnoGet();
            /* timout is to be expected multiple times during runtime of the endpoint */
            if (errNo != ETIMEDOUT) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - Error receiving message, return: %zd, errno %d", len, errNo);
            }
        }
    }
    free(pBuf);
}

/******************************************************************************
 *
 * udpServerEndpointListenPThread - listen thread function
 *
 * This routine is used a entry point in the listening thread.
 *
 * RETURNS: N/A
 */

void* localServerEndpointListenPThread(void* pUsrArgs)
{
    LCL_SRV_EPOINT* lServerEndpoint = (LCL_SRV_EPOINT*)pUsrArgs;

    localServerEndpointListen(lServerEndpoint);

    return NULL;
}

/******************************************************************************
 *
 * localServerEndpointSend - send data on local server endpoint
 *
 * This routine sends on local socket to the local client endpoint.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not open file descriptor
 *            - can not send message
 *  - (OK) - operation succeeded
 */

STATUS localServerEndpointSend(LCL_SRV_EPOINT* pLclSrvEndp, uint8_t* pData, uint32_t length)
{
    mqd_t mqd;

    mqd = localServerEndpointGetClntFd(pLclSrvEndp);
    if (mqd == ERROR) {
        int errNo = errnoGet();
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to open server message queue to client %d for write"
            " only ! errno: %d",
            pLclSrvEndp->destId,
            errNo);
        return ERROR;
    }

    struct timespec ntp;
    ntp.tv_sec = 0;
    ntp.tv_nsec = SOMEIP_MQ_COMMUNICATION_TIMEOUT_NS;
    if (mq_timedsend(mqd, (const char*)pData, length, MQ_PRIO_MAX - 1, &ntp) == ERROR) {
        int errNo = errnoGet();
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Couldn't send %s of length %d on file descriptor %d, errno "
            "%d!",
            (char*)pData,
            length,
            mqd,
            errNo);
        return ERROR;
    }

    return OK;
}

/******************************************************************************
 *
 * localServerEndpointStop - stop server endpoint
 *
 * This function is used to stop local server endpoint
 *
 * RETURNS: N/A
 */

void localServerEndpointStop(LCL_SRV_EPOINT* pLclSrvEndp)
{
    pLclSrvEndp->rcvRunning = FALSE;
    return;
}

/******************************************************************************
 *
 * localServerEndpointSend - send data on local server endpoint
 *
 * This routine sends on local socket to the local client endpoint.
 *
 * RETURNS: STATUS
 *  - (ERROR) - can not open file descriptor
 *            - can not send message
 *  - (OK) - operation succeeded
 */

LOCAL mqd_t localServerEndpointGetClntFd(LCL_SRV_EPOINT* pLclSrvEndp)
{
    LCL_SRV_EP_CLNT_NODE* pCn = NULL;
    char qName[SOMEIP_MQ_NAME_LEN];
    struct mq_attr attrib;
    mqd_t mqd;

    SLIST_FOREACH(pCn, &pLclSrvEndp->clntLst, node)
    {
        if (pCn->info.clntId == pLclSrvEndp->destId) {
            return pCn->info.mqd;
        }
    }

    attrib.mq_flags = 0;
    attrib.mq_maxmsg = SOMEIP_MAX_MSG_NR;
    attrib.mq_msgsize = SOMEIP_MAX_LOC_MSG_SIZE;

    (void)snprintf(qName, SOMEIP_MQ_NAME_LEN, SOMEIP_MQ_NAME_PAT_CLNT, pLclSrvEndp->destId);

    mqd = mq_open((char*)qName, O_WRONLY | O_CREAT, SOMEIP_FIFO_PERMISSIONS, &attrib);
    if (ERROR == mqd) {
        return mqd;
    }

    pCn = calloc(1, sizeof(LCL_SRV_EP_CLNT_NODE));
    if (NULL == pCn) {
        (void)mq_close(mqd);
        return ERROR;
    }
    pCn->info.clntId = pLclSrvEndp->destId;
    pCn->info.mqd = mqd;
    SLIST_NEXT(pCn, node) = NULL;
    SLIST_INSERT_HEAD(&pLclSrvEndp->clntLst, pCn, node);

    return mqd;
}
