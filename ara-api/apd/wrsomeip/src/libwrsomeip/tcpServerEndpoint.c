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
TCP socket server endpoint implementation.
*/

/* includes */

#include <stdlib.h> /* for dynamic memory management */
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <unistd.h>
#include <errno.h>

#include <wrsomeip/someipTypes.h>
#include <wrsomeip/tcpServerEndpoint.h>
#include <wrsomeip/someipMessage.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/serviceApplication.h>
#include <wrsomeip/someipUtil.h>

/* defines */

#ifdef SOMEIP_TCP_SRV_EP_DBG_ON

#    define SOMEIP_DBG_RX 0x00000001
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t tcpServerEndpointDbgMask = SOMEIP_DBG_RX;

#    define SOMEIP_DBG(mask, ...)                                  \
        if ((tcpServerEndpointDbgMask & mask) != SOMEIP_DBG_OFF) { \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__);  \
        }
#else
#    define SOMEIP_DBG(mask, ...)
#endif /* SOMEIP_TCP_SRV_EP_DBG_ON */

#define SEND_FAIL -1
#define APP_RUNNING 1

/* forward declarations */

LOCAL void tcpServerEndpointReceiver(TCP_RMT_EP_NODE* pRmtEpN);
LOCAL void* tcpServerEndpointReceiverPThread(void* pUserArgs);

/*******************************************************************************
 *
 * tcpServerEndpointNew - allocate new TCP server endpoint
 *
 * This routine allocates and initializes a new endpoint for TCP server
 *
 * RETURNS: pointer to the new endpoint
 */

TCP_SRV_EPOINT* tcpServerEndpointNew(void)
{
    return calloc(1, sizeof(TCP_SRV_EPOINT));
}

/*******************************************************************************
 *
 * tcpServerEndpointDelete - delete TCP server endpoint
 *
 * This routine cleans up the existing endpoint and frees allocated memory.
 *
 * RETURNS: N/A
 */

void tcpServerEndpointDelete(TCP_SRV_EPOINT* pTcpSEp)
{
    free(pTcpSEp);
}

/*******************************************************************************
 *
 * tcpServerEndpointCreate - create TCP server endpoint
 *
 * This routine initializes the TCP socket for the server endpoint.
 *
 * RETURNS: STATUS
 *  - (-EOPNOTSUPP) - can not create socket
 *  - (ERROR) - can not bind socket to address
 *  - (OK) - operation succeeded
 */

STATUS tcpServerEndpointCreate(TCP_SRV_EPOINT* pTcpSEp)
{
    ADDR_INFO* pAddr = &pTcpSEp->lAddr;
    int lReuse;

    if (OK != someipGetAddrInfo(pTcpSEp->pUnicast, pTcpSEp->lPort, SOCK_STREAM, &pTcpSEp->lAddr)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for tcp server endpoint.");
        return ERROR;
    }

    SLIST_INIT(&pTcpSEp->rmtEpLst);

    pTcpSEp->sockFd = socket(pAddr->family, SOCK_STREAM, pAddr->protocol);

    if (pTcpSEp->sockFd < 0) {
        int errnum;
        errnum = errnoGet();
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "SOME-IP - server endpoint TCP socket create error [%d:%s]", errnum, strerror(errnum));
        return (-EOPNOTSUPP);
    }

    lReuse = 1;
    if (setsockopt(pTcpSEp->sockFd, SOL_SOCKET, SO_REUSEADDR, (void*)&lReuse, sizeof(lReuse)) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - endpoint TCP socket can not set reuse "
            "address,  errno %d",
            errnoGet());
        (void)close(pTcpSEp->sockFd);
        return ERROR;
    }

    if (bind(pTcpSEp->sockFd, &pAddr->addr, (socklen_t)pAddr->addrlen) < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - server endpoint TCP socket can not bind, errno ="
            " %d",
            errnoGet());
        (void)close(pTcpSEp->sockFd);
        return ERROR;
    }

    pTcpSEp->isConnectionClosed = FALSE;

    if (pthread_mutex_init(&pTcpSEp->tcpMutex, NULL) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - server endpoint TCP mutex init failed");
        (void)close(pTcpSEp->sockFd);
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * tcpServerEndpointListen - listen on TCP server endpoint
 *
 * This routine starts listening on the server socket. Once one client connects
 * it starts a separate client thread that will wait for receiving data that
 * will be passed to the callback routine.
 *
 * RETURNS: N/A
 */

void tcpServerEndpointListen(TCP_SRV_EPOINT* pTcpSEp)
{
    socklen_t cLen;
    struct sockaddr_in cAddr;
    int tStatus;

    if (listen(pTcpSEp->sockFd, SOMEIP_SERV_MAX_CLIENTS) == -1) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "tcpServerEndPoint:"
            "error create listening, errno = %d",
            errnoGet());
        return;
    }

    cLen = sizeof(struct sockaddr);

    while (!pTcpSEp->isConnectionClosed) {
        TCP_RMT_EP_NODE* pRmtEpN;
        char address[INET6_ADDRSTRLEN];

        int cSock;
        cSock = accept(pTcpSEp->sockFd, (struct sockaddr*)&cAddr, &cLen);
        if (cSock < 0) {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "tcpServerEndPoint: accept error %d", errnoGet());
            continue;
        }

        SOMEIP_LOG(SOMEIP_LOG_INFO,
            "tcpServerEndPoint: new client connected -> start receiver "
            "thread");

        pTcpSEp->sockFdCl = cSock;

        pRmtEpN = malloc(sizeof(TCP_RMT_EP_NODE));
        if (pRmtEpN == NULL) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "tcpServerEndPoint: could not malloc tcp remote ep");
            continue;
        }
        pRmtEpN->info.pSrvEp = pTcpSEp;
        pRmtEpN->info.sockFd = cSock;
        pRmtEpN->info.rPort = ntohs(cAddr.sin_port);
        SLIST_NEXT(pRmtEpN, node) = NULL;

        if (cAddr.sin_family == AF_INET) {
            inet_ntop(AF_INET, &cAddr.sin_addr, address, sizeof(address));
        } else if (cAddr.sin_family == AF_INET6) {
            struct in6_addr inaddr6;
            inaddr6 = ((struct sockaddr_in6*)&cAddr)->sin6_addr;
            inet_ntop(AF_INET6, &inaddr6.s6_addr, address, sizeof(address));
        }

        if (OK != someipGetAddrInfo(address, pRmtEpN->info.rPort, SOCK_STREAM, &pRmtEpN->info.rAddr)) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for tcp remote endpoint.");
            free(pRmtEpN);
            continue;
        }

        tStatus = someipThreadCreate(
            &(pRmtEpN->info.thrId), &tcpServerEndpointReceiverPThread, (void*)pRmtEpN, "sipSrvRcv");

        if (tStatus) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can't create thread %lu, err: %d", pRmtEpN->info.thrId, tStatus);
            free(pRmtEpN);
            continue;
        }

        /* inform about accepted client */

        pTcpSEp->pAcceptCbk(pRmtEpN);

        pthread_mutex_lock(&(pTcpSEp->tcpMutex));
        SLIST_INSERT_HEAD(&(pTcpSEp->rmtEpLst), pRmtEpN, node);
        pthread_mutex_unlock(&(pTcpSEp->tcpMutex));

        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "tcpServerEndPoint: client connected ");
    }

    /* clean up all receiver threads */
    pthread_mutex_lock(&(pTcpSEp->tcpMutex));
    while (!SLIST_EMPTY(&(pTcpSEp->rmtEpLst))) {
        TCP_RMT_EP_NODE* pRmtEpN;
        pRmtEpN = SLIST_FIRST(&(pTcpSEp->rmtEpLst));
        shutdown(pRmtEpN->info.sockFd, SHUT_RDWR);
        if (pthread_join(pRmtEpN->info.thrId, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "tcpServerEndPoint: error join client [%d:%d]",
                pRmtEpN->info.rAddr.protocol,
                pRmtEpN->info.rPort);
        }
        SLIST_REMOVE_HEAD(&(pTcpSEp->rmtEpLst), node);
        free(pRmtEpN);
    }
    pthread_mutex_unlock(&(pTcpSEp->tcpMutex));
    return;
}

/*******************************************************************************
 *
 * tcpSrvEpLstnThrd - listen thread function
 *
 * This routine is used a entry point in the listening thread.
 *
 * RETURNS: NULL
 */

void* tcpSrvEpLstnThrd(void* pUserArgs)
{
    TCP_SRV_EPOINT* pTcpSEp = (TCP_SRV_EPOINT*)pUserArgs;

    tcpServerEndpointListen(pTcpSEp);

    return NULL;
}

/*******************************************************************************
 *
 * tcpServerEndpointSend - send data on TCP server endpoint
 *
 * This routine sends on TCP socket to the remote TCP client endpoint.
 *
 * RETURNS: N/A
 */

STATUS tcpServerEndpointSend(TCP_RMT_EP_NODE* pRmtEpN, uint8_t* pData, uint32_t length)
{
    ssize_t bytesSent;

    bytesSent = send(pRmtEpN->info.sockFd, pData, length, 0);

    if (bytesSent < (ssize_t)length) {
        if (bytesSent == SEND_FAIL) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send %s of length %d on socket file "
                "descriptor %d, errno %d!",
                (char*)pData,
                length,
                pRmtEpN->info.sockFd,
                errnoGet());
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send %s of length %d on socket file "
                "descriptor %d, nr of bytes sent %ld!",
                (char*)pData,
                length,
                pRmtEpN->info.sockFd,
                bytesSent);
            return tcpServerEndpointSend(pRmtEpN, pData + bytesSent, (uint32_t)(length - bytesSent));
        }
        return ERROR;
    }
    return OK;
}

/*******************************************************************************
 *
 * tcpServerEndpointStop - stop server endpoint
 *
 * This routine is used to stop the server endpoint.
 *
 * RETURNS: N/A
 */

void tcpServerEndpointStop(TCP_SRV_EPOINT* pTcpSEp)
{
    if (pTcpSEp != NULL) {
        pTcpSEp->isConnectionClosed = TRUE;
        shutdown(pTcpSEp->sockFd, SHUT_RDWR);
        (void)close(pTcpSEp->sockFd);
        pthread_mutex_destroy(&(pTcpSEp->tcpMutex));
    }
    return;
}

/*******************************************************************************
 *
 * tcpServerEndpointReceiver - receiver task for TCP server endpoint
 *
 * This routine is waiting for receiving message from already connected client.
 *
 * RETURNS: N/A
 */

LOCAL void tcpServerEndpointReceiver(TCP_RMT_EP_NODE* pRmtEpN)
{
    int len;
    uint8_t* pBuf;
    TCP_SRV_EPOINT* pTcpSEp = pRmtEpN->info.pSrvEp;

    pBuf = malloc(SOMEIP_MSG_LEN_MAX);

    if (pBuf == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "tcpServerEndPoint: could not malloc buffer");
        return;
    }

    while (!pTcpSEp->isConnectionClosed) {
        memset(pBuf, 0, SOMEIP_MSG_LEN_MAX);
        len = (int)recv(pRmtEpN->info.sockFd, pBuf, SOMEIP_MSG_LEN_MAX, 0);
        if (len > 0) {
            SOMEIP_DBG(SOMEIP_DBG_RX,
                "tcpServerEndPoint: new message from client -> call"
                " receive callback");
            pTcpSEp->pRcvCbk(pRmtEpN, pBuf, len);
        } else if (len == 0) {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "tcpServerEndPoint: client disconnected");
            break;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "tcpServerEndPoint: socket receive error, return: %d,"
                " errno: %d",
                len,
                errnoGet());
            break;
        }
    }
    close(pRmtEpN->info.sockFd);
    free(pBuf);

    return;
}

/*******************************************************************************
 *
 * tcpServerEndpointReceiverPThread - receive thread function
 *
 * This routine is used a entry point in the reciving thread.
 *
 * RETURNS: N/A
 */

LOCAL void* tcpServerEndpointReceiverPThread(void* pUserArgs)
{
    TCP_RMT_EP_NODE* pRmtEpN = (TCP_RMT_EP_NODE*)pUserArgs;

    tcpServerEndpointReceiver(pRmtEpN);

    return NULL;
}

/*******************************************************************************
 *
 * tcpServerGetRmtEpByAddr - get remote endpoint based on its address
 *
 * This routine is used to return the remote endpoint based on its location.
 *
 * RETURNS:
 * - pointer to remote endpoint if found
 * - NULL otherwise
 */

TCP_RMT_EP_NODE* tcpServerGetRmtEpByAddr(TCP_SRV_EPOINT* pTcpSEp, ADDR_INFO* pAddrInfo)
{
    TCP_RMT_EP_NODE* pRmtEpN = NULL;

    SLIST_FOREACH(pRmtEpN, &(pTcpSEp->rmtEpLst), node)
    {
        if (0 == memcmp(&pRmtEpN->info.rAddr, pAddrInfo, sizeof(ADDR_INFO))) {
            return pRmtEpN;
        }
    }

    return NULL;
}
