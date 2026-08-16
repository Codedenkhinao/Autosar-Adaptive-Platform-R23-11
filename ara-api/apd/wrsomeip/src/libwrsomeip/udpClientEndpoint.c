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
UDP client endpoint implementation.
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
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>

#include <wrsomeip/udpClientEndpoint.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>

/* defines */

#ifdef SOMEIP_UDP_CLNT_EP_DBG_ON

#    define SOMEIP_DBG_RX 0x00000001
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t udpClntEndpointDbgMask = SOMEIP_DBG_RX;

#    define SOMEIP_DBG(mask, ...)                                 \
        if ((udpClntEndpointDbgMask & mask) != SOMEIP_DBG_RX) {   \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__); \
        }
#else
#    define SOMEIP_DBG(mask, ...)
#endif /* SOMEIP_UDP_CLNT_EP_DBG_ON */

#define SOCK_ADDR_IN6_PTR(sa) ((struct sockaddr_in6*)(sa))
#define SOCK_ADDR_IN6_ADDR(sa) SOCK_ADDR_IN6_PTR(sa)->sin6_addr
#define SEND_FAIL -1

/*******************************************************************************
 *
 * udpClientEndpointNew - allocate new UDP client endpoint
 *
 * This routine allocates and initializes a new endpoint for UDP client
 *
 * RETURNS: pointer to the new endpoint
 */

UDP_CLNT_EPOINT* udpClientEndpointNew(void)
{
    return calloc(1, sizeof(UDP_CLNT_EPOINT));
}

/*******************************************************************************
 *
 * udpClientEndpointDelete - delete UDP client endpoint
 *
 * This routine cleans up the existing endpoint and frees allocated memory.
 *
 * RETURNS: N/A
 */

void udpClientEndpointDelete(UDP_CLNT_EPOINT* pUdpCEp)
{
    if (pUdpCEp != NULL) {
        free(pUdpCEp);
    }

    return;
}

/*******************************************************************************
 *
 * udpClientEndpointCreate - create UDP client endpoint
 *
 * This routine initializes the UDP socket the client endpoint.
 * The caller should set IP address and port number in the endpoint structure
 * prior calling this routine, eg.:
 * endpoint->lAddr = inet_addr (CLIENT_IP_ADDR);
 * endpoint->lPort = CLIENT_PORT_NUM;
 *
 * RETURNS: STATUS
 *  - (-EOPNOTSUPP) - can not create socket
 *  - (ERROR) - can not bind socket to address
 *  - (OK) - operation succeeded
 */

STATUS udpClientEndpointCreate(UDP_CLNT_EPOINT* pUdpCEp)
{
    int lReuse;

    if (OK != someipGetAddrInfo(pUdpCEp->pUnicast, pUdpCEp->lPort, SOCK_DGRAM, &pUdpCEp->lAddr)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for udp client endpoint.");
        return ERROR;
    }

    pUdpCEp->sockFd = socket(pUdpCEp->lAddr.family, SOCK_DGRAM, pUdpCEp->lAddr.protocol);
    if (pUdpCEp->sockFd < 0) {
        int errnum;
        errnum = errnoGet();
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "SOME-IP - cleint endpoint UDP socket create error [%d:%s]", errnum, strerror(errnum));
        return (-EOPNOTSUPP);
    }

    lReuse = 1;
    if (setsockopt(pUdpCEp->sockFd, SOL_SOCKET, SO_REUSEADDR, (void*)&lReuse, sizeof(lReuse)) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - endpoint UDP socket can not set reuse address - "
            "error %d",
            errnoGet());
        (void)close(pUdpCEp->sockFd);
        return ERROR;
    }
    if (setsockopt(pUdpCEp->sockFd, SOL_SOCKET, SO_REUSEPORT, (void*)&lReuse, sizeof(lReuse)) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - endpoint UDP socket can not set reuse port - "
            "error %d",
            errnoGet());
        (void)close(pUdpCEp->sockFd);
        return ERROR;
    }

    if (bind(pUdpCEp->sockFd, &pUdpCEp->lAddr.addr, (socklen_t)pUdpCEp->lAddr.addrlen) < 0) {
        int errnum;
        errnum = errnoGet();
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - endpoint UDP socket can not bind %d", errnum);
        (void)close(pUdpCEp->sockFd);
        return ERROR;
    }

    if (pUdpCEp->lPort == 0) /* get the port assigned by the system */
    {
        struct sockaddr_in sin;
        socklen_t len = sizeof(struct sockaddr_in);
        if (getsockname(pUdpCEp->sockFd, (struct sockaddr*)&sin, &len) != OK) {
            int errnum;
            errnum = errnoGet();
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "SOME-IP - UDP clnt endpoint socket can not get "
                "assigned port %d",
                errnum);
        } else {
            pUdpCEp->lPort = ntohs(sin.sin_port);
        }
    }

    pUdpCEp->receiver_running = TRUE;
    return OK;
}

/*******************************************************************************
 *
 * udpClientEndpointSend - send data on UDP client endpoint
 *
 * This routine sends on UDP socket to the UDP server.
 *
 * RETURNS: N/A
 */

STATUS udpClientEndpointSend(UDP_CLNT_EPOINT* pUdpCEp, uint8_t* pData, uint32_t length)
{
    ssize_t bytesSent;

    if (IN6_IS_ADDR_LINKLOCAL(&SOCK_ADDR_IN6_ADDR(&pUdpCEp->lAddr.addr))) {
        SOCK_ADDR_IN6_PTR(&pUdpCEp->sAddr.addr)->sin6_scope_id = SOCK_ADDR_IN6_PTR(&pUdpCEp->lAddr.addr)->sin6_scope_id;
    }
    bytesSent = sendto(pUdpCEp->sockFd, pData, length, 0, &pUdpCEp->sAddr.addr, (socklen_t)pUdpCEp->sAddr.addrlen);
    if (bytesSent < (ssize_t)length) {
        if (bytesSent == SEND_FAIL) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send %s of length %d on socket file "
                "descriptor %d, errno %d!",
                (char*)pData,
                length,
                pUdpCEp->sockFd,
                errnoGet());
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send %s of length %d on socket file "
                "descriptor %d, nr of bytes sent %ld!",
                (char*)pData,
                length,
                pUdpCEp->sockFd,
                bytesSent);

            /*
             * TODO: try to send all the bytes
             */
        }
        return ERROR;
    }
    return OK;
}

/*******************************************************************************
 *
 * udpClientEndpointListen - listen on client endpoint
 *
 * This routine tries to read on socket. In case some data is received it will be
 * passed to the configured callback routine.
 *
 * RETURNS: N/A
 */

void udpClientEndpointListen(UDP_CLNT_EPOINT* pUdpCEp)
{
    struct sockaddr_storage from;
    socklen_t fromLen;
    uint8_t* pBuf;

    pBuf = malloc(SOMEIP_SD_MAX_UDP_PAYLOAD);

    if (pBuf == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "udpClientEndpoint: could not malloc buffer");
        return;
    }

    while (pUdpCEp->receiver_running) {
        memset(pBuf, 0, SOMEIP_SD_MAX_UDP_PAYLOAD);
        fromLen = sizeof(struct sockaddr_in);
        int len;
        len = (int)recvfrom(pUdpCEp->sockFd, pBuf, SOMEIP_SD_MAX_UDP_PAYLOAD, 0, (struct sockaddr*)&from, &fromLen);
        if (len > 0) /* there is data to process */
        {

            SOMEIP_DBG(SOMEIP_DBG_RX,
                "udpClientEndpoint: new message from server "
                "-> call receive callback");
            pUdpCEp->fromAddr.addr = *((struct sockaddr*)&from);
            pUdpCEp->fromAddr.addrlen = fromLen;
            pUdpCEp->fromAddr.family = from.ss_family;
            pUdpCEp->pRcvCbk(pUdpCEp, pBuf, len);
        } else if (len == 0) {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "udpClientEndPoint: socket closed, finish listening");
            free(pBuf);
            (void)close(pUdpCEp->sockFd);
            return;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "udpClientEndPoint: socket receive error %d", errnoGet());
            free(pBuf);
            (void)close(pUdpCEp->sockFd);
            return;
        }
    }

    free(pBuf);
    (void)close(pUdpCEp->sockFd);
    return;
}

/*******************************************************************************
 *
 * udpClientEndpointListenPThread - listen thread function
 *
 * This routine is used a entry point in the listening thread.
 *
 * RETURNS: NULL
 */

void* udpClientEndpointListenPThread(void* pUserArgs)
{
    UDP_CLNT_EPOINT* pUdpCEp = (UDP_CLNT_EPOINT*)pUserArgs;

    udpClientEndpointListen(pUdpCEp);

    return NULL;
}

/*******************************************************************************
 *
 * udpClientEndpointStop - stop client endpoint
 *
 * This routine is to stop UDP client endpoint
 *
 * RETURNS: N/A
 */

void udpClientEndpointStop(UDP_CLNT_EPOINT* pUdpCEp)
{
    pUdpCEp->receiver_running = FALSE;
    (void)shutdown(pUdpCEp->sockFd, SHUT_RDWR);
    return;
}
