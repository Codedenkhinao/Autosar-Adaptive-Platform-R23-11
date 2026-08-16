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
TCP socket client endpoint implementation.
*/

// Enable the s6_addr32 union field of struct in6_addr
#ifndef _DEFAULT_SOURCE
#    define _DEFAULT_SOURCE 1
#endif

/* includes */

#include <stdio.h>
#include <stdlib.h> /* for dynamic memory management */
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>

#include <wrsomeip/tcpClientEndpoint.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>

/* defines */

#ifdef SOMEIP_TCP_CLNT_EP_DBG_ON

#    define SOMEIP_DBG_RX 0x00000001
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t tcpClntEndpointDbgMask = SOMEIP_DBG_RX;

#    define SOMEIP_DBG(mask, ...)                                 \
        if ((tcpClntEndpointDbgMask & mask) != SOMEIP_DBG_OFF) {  \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__); \
        }
#else
#    define SOMEIP_DBG(mask, ...)
#endif /* SOMEIP_TCP_CLNT_EP_DBG_ON */

#define SOCK_ADDR_IN6_PTR(sa) ((struct sockaddr_in6*)(sa))
#define SOCK_ADDR_IN6_ADDR(sa) SOCK_ADDR_IN6_PTR(sa)->sin6_addr
#define SEND_FAIL -1
#define TCP_ERROR_COUNT_LIMIT 10

/******************************************************************************
 *
 * tcpClientEndpointNew - allocate new TCP client endpoint
 *
 * This routine allocates and initializes a new endpoint for TCP client
 *
 * RETURNS: pointer to the new endpoint
 */

TCP_CLNT_EPOINT* tcpClientEndpointNew(void)
{
    return calloc(1, sizeof(TCP_CLNT_EPOINT));
}

/******************************************************************************
 *
 * tcpClientEndpointStop - stop client endpoint
 *
 * This function is used to stop the endpoint
 *
 * RETURNS: N/A
 */

void tcpClientEndpointStop(TCP_CLNT_EPOINT* pTcpCEp)
{
    pTcpCEp->isConnectionClosed = TRUE;
    shutdown(pTcpCEp->sockFd, SHUT_RDWR);
    pthread_mutex_destroy(&pTcpCEp->tcpMutex);

    return;
}

/******************************************************************************
 *
 * tcpClientEndpointDelete - delete TCP client endpoint
 *
 * This routine cleans up the existing endpoint and frees allocated memory.
 *
 * RETURNS: N/A
 */

void tcpClientEndpointDelete(TCP_CLNT_EPOINT* pTcpCEp)
{
    free(pTcpCEp);
}

/******************************************************************************
 *
 * tcpClientEndpointCreate - create TCP client endpoint
 *
 * This routine initializes the TCP socket client endpoint.
 * The caller should set IP address and port number in the endpoint structure
 * prior calling this routine, eg.:
 * endpoint->sAddr = inet_addr (CLIENT_IP_ADDR);
 * endpoint->sPort = CLIENT_PORT_NUM;
 *
 * RETURNS: STATUS
 *  - (-EOPNOTSUPP) - can not create socket
 *  - (ERROR) - can not bind socket to address
 *  - (OK) - operation succeeded
 */

STATUS tcpClientEndpointCreate(TCP_CLNT_EPOINT* pTcpCEp)
{
    pTcpCEp->sockFd = socket(pTcpCEp->sAddr.family, SOCK_STREAM, pTcpCEp->sAddr.protocol);
    if (pTcpCEp->sockFd < 0) {
        int errnum;
        errnum = errnoGet();

        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - client endpoint TCP socket create error"
            " [errnum: %d][strerror: %s]",
            errnum,
            strerror(errnum));
        return (-EOPNOTSUPP);
    }

    if (OK != someipGetAddrInfo(pTcpCEp->pUnicast, pTcpCEp->lPort, SOCK_STREAM, &pTcpCEp->lAddr)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for tcp client endpoint");
        return FALSE;
    }

    if (IN6_IS_ADDR_LINKLOCAL(&SOCK_ADDR_IN6_ADDR(&pTcpCEp->lAddr.addr))) {
        SOCK_ADDR_IN6_PTR(&pTcpCEp->sAddr.addr)->sin6_scope_id = SOCK_ADDR_IN6_PTR(&pTcpCEp->lAddr.addr)->sin6_scope_id;
    }

    if (bind(pTcpCEp->sockFd, &pTcpCEp->lAddr.addr, (socklen_t)pTcpCEp->lAddr.addrlen) < 0) {
        int errnum;
        errnum = errnoGet();
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - endpoint TCP socket can not bind %d", errnum);
        (void)close(pTcpCEp->sockFd);
        return ERROR;
    }

    if (pTcpCEp->lPort == 0) /* get the port assigned by the system */
    {
        struct sockaddr_in sin;
        socklen_t len = sizeof(struct sockaddr_in);
        if (getsockname(pTcpCEp->sockFd, (struct sockaddr*)&sin, &len) != OK) {
            int errnum;
            errnum = errnoGet();
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "SOME-IP - TCP clnt endpoint socket can not get"
                " assigned port %d",
                errnum);
        } else {
            pTcpCEp->lPort = ntohs(sin.sin_port);
        }
    }

    if (pthread_mutex_init(&pTcpCEp->tcpMutex, NULL) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - client endpoint TCP mutex init failed");
        (void)close(pTcpCEp->sockFd);
        return (-EOPNOTSUPP);
    }

    return OK;
}

/******************************************************************************
 *
 * tcpClientEndpointConnect - connect to TCP server
 *
 * This routine connects to server TCP socket endpoint.
 *
 * RETURNS:
 * - TRUE - connection successfully done
 * - FALSE - connection failed
 *
 * ERRNO: N/A
 */

LOCAL BOOL tcpClientEndpointConnect(TCP_CLNT_EPOINT* pTcpCEp)
{

    pthread_mutex_lock(&(pTcpCEp->tcpMutex));

    if (pTcpCEp->isConnectionClosed) {
        pthread_mutex_unlock(&(pTcpCEp->tcpMutex));
        return FALSE;
    }
    pthread_mutex_unlock(&(pTcpCEp->tcpMutex));

    if (!pTcpCEp->isConnected) {
        pthread_mutex_lock(&(pTcpCEp->tcpMutex));
        if (!pTcpCEp->isConnected) {
            if (connect(pTcpCEp->sockFd, &pTcpCEp->sAddr.addr, (socklen_t)pTcpCEp->sAddr.addrlen) == -1) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "SOME-IP - client endpoint TCP socket can not "
                    "connect errno = %d",
                    errnoGet());
                pthread_mutex_unlock(&(pTcpCEp->tcpMutex));
                return FALSE;
            }
            pTcpCEp->isConnected = TRUE;
        }
        pthread_mutex_unlock(&(pTcpCEp->tcpMutex));
    }
    return TRUE;
}

/******************************************************************************
 *
 * tcpClientEndpointSend - send data on TCP client endpoint
 *
 * This routine sends on client TCP socket endpoint to server TCP socket
 * endpoint.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 */

STATUS tcpClientEndpointSend(TCP_CLNT_EPOINT* pTcpCEp, uint8_t* pData, uint32_t length)
{
    ssize_t bytesSent;

    if (!tcpClientEndpointConnect(pTcpCEp)) {
        return ERROR;
    }

    bytesSent = send(pTcpCEp->sockFd, pData, length, 0);

    if (bytesSent < (ssize_t)length) {
        if (bytesSent == SEND_FAIL) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send data of length %d on socket file "
                "descriptor %d, errno %d!",
                length,
                pTcpCEp->sockFd,
                errnoGet());

            pTcpCEp->isConnected = FALSE;
            return ERROR;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send data of length %d on socket file "
                "descriptor %d, nr of bytes sent %ld!",
                length,
                pTcpCEp->sockFd,
                bytesSent);

            return tcpClientEndpointSend(pTcpCEp, pData + bytesSent, (uint32_t)(length - bytesSent));
        }
        return ERROR;
    }

    return OK;
}

/******************************************************************************
 *
 * tcpClientEndpointListen - receiver task for TCP client endpoint
 *
 * This routine is waiting for receiving message from server.
 *
 * RETURNS: N/A
 *
 * ERRNO: N/A
 */

void tcpClientEndpointListen(TCP_CLNT_EPOINT* pTcpCEp)
{
    uint8_t* pBuf;
    int errCnt = 0;

    if (!tcpClientEndpointConnect(pTcpCEp)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "tcpClientEndpointConnect ERROR");
        return;
    }
    pBuf = malloc(SOMEIP_MSG_LEN_MAX);

    if (pBuf == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "tcpClientEndPoint: could not malloc bufferi, errno %d", errnoGet());
        return;
    }
    while (!pTcpCEp->isConnectionClosed) {
        memset(pBuf, 0, SOMEIP_MSG_LEN_MAX);
        int n;
        n = (int)recv(pTcpCEp->sockFd, pBuf, SOMEIP_MSG_LEN_MAX, 0);
        if (n > 0) {
            SOMEIP_DBG(SOMEIP_DBG_RX,
                "tcpClientEndPoint: new message from server -> call "
                "receive callback");
            errCnt = 0;
            pTcpCEp->pRcvCbk(pTcpCEp, pBuf, n);
        } else if (n == 0) {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "tcpClientEndPoint: disconnected");
            pTcpCEp->isConnected = FALSE;
            break;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "tcpClientEndPoint: socket receive error, errno: %d", errnoGet());

            if (++errCnt == TCP_ERROR_COUNT_LIMIT) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "tcpClientEndPoint: unstable connection, close it");
                pTcpCEp->isConnected = FALSE;
                tcpClientEndpointStop(pTcpCEp);
                break;
            }
        }
    }
    (void)close(pTcpCEp->sockFd);
    free(pBuf);
    return;
}

/******************************************************************************
 *
 * tcpClientEndpointListenPThread - listen thread function
 *
 * This routine is used a entry point in the listening thread.
 *
 * RETURNS: NULL
 */

void* tcpClientEndpointListenPThread(void* pUserArgs)
{
    TCP_CLNT_EPOINT* pTcpCEp = (TCP_CLNT_EPOINT*)pUserArgs;

    tcpClientEndpointListen(pTcpCEp);

    return NULL;
}
