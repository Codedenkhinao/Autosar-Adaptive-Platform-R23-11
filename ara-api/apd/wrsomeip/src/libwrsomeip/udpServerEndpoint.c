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
UDP server endpoint implementation.
*/

// Define this in order to get _USE_MISC for enabling struct ip_mreq from <netinet/in.h>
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
#include <pthread.h>
#include <unistd.h>
#include <net/if.h>
#include <errno.h>

#include <wrsomeip/udpServerEndpoint.h>
#include <wrsomeip/someipMessage.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>

/* defines */

#ifdef SOMEIP_UDP_SRV_EP_DBG_ON

#    define SOMEIP_DBG_RX 0x00000001
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t udpServerEndpointDbgMask = SOMEIP_DBG_RX;

#    define SOMEIP_DBG(mask, ...)                                  \
        if ((udpServerEndpointDbgMask & mask) != SOMEIP_DBG_OFF) { \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__);  \
        }
#else
#    define SOMEIP_DBG(mask, ...)
#endif /* SOMEIP_UDP_SRV_EP_DBG_ON */

#define SOCKET_FAIL -1
#define OPT_VAL_1 1
#define ADR_LINK_LOCAL_SCOPE 2

/*******************************************************************************
 *
 * udpServerEndpointNew - allocate new UDP server endpoint
 *
 * This routine allocates and initializes a new endpoint for UDP server
 *
 * RETURNS: pointer to the new endpoint
 */

UDP_SRV_EPOINT* udpServerEndpointNew(void)
{
    UDP_SRV_EPOINT* pUdpSEp;

    pUdpSEp = calloc(1, sizeof(UDP_SRV_EPOINT));
    if (pUdpSEp != NULL) {
        pUdpSEp->sockFd = SOCKET_FAIL;
    }

    return pUdpSEp;
}

/*******************************************************************************
 *
 * udpServerEndpointDelete - delete UDP server endpoint
 *
 * This routine cleans up the existing endpoint and frees allocated memory.
 *
 * RETURNS: N/A
 */

void udpServerEndpointDelete(UDP_SRV_EPOINT* pUdpSEp)
{
    if (pUdpSEp != NULL) {

        free(pUdpSEp);
    }

    return;
}

/*******************************************************************************
 *
 * udpServerEndpointCreate - create UDP server endpoint
 *
 * This routine initializes the UDP socket for the server endpoint.
 * The caller should set IP address and port number in the endpoint structure
 * prior calling this routine, eg.:
 * endpoint->lAddr = inet_addr (SERVER_IP_ADDR);
 * endpoint->lPort = SERVER_PORT_NUM;
 *
 * RETURNS: STATUS
 *  - (-EOPNOTSUPP) - can not create socket
 *  - (-EBADF ) - argument is not a valid descriptor
 *  - (-ENOPROTOOPT ) - the option is unknown at the level indicatied
 *  - (-ENOTSOCK ) - the argument is not a socket)
 *  - (-EINVAL ) - invalid value in option value
 *  - (-EFAULT ) - the address pointed is not a valid part of the address space
 *  - (ERROR) - can not bind socket to address
 *  - (OK) - operation succeeded
 */

STATUS udpServerEndpointCreate(UDP_SRV_EPOINT* pUdpSEp)
{
    int lReuse;
    char loop;
    ADDR_INFO* pAddr;
    struct in_addr ifAddr;
    struct ip_mreq imr;
    struct ipv6_mreq imr6;

    if (pUdpSEp->pUnicast == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - unicast address not specified");
        return ERROR;
    }

    if (pUdpSEp->mcast && pUdpSEp->pMulticast == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - multicast address not specified");
        return ERROR;
    }

    if (OK != someipGetAddrInfo(pUdpSEp->pUnicast, pUdpSEp->lPort, SOCK_DGRAM, &pUdpSEp->lAddr)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for tcp server endpoint.");
        return ERROR;
    }

    if (pUdpSEp->mcast) {
        if (OK != someipGetAddrInfo(pUdpSEp->pMulticast, pUdpSEp->lPort, SOCK_DGRAM, &pUdpSEp->mAddr)) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - can not get multicast address info");
            return ERROR;
        }

        pAddr = &pUdpSEp->mAddr;
    } else {
        pAddr = &pUdpSEp->lAddr;
    }

    pUdpSEp->sockFd = socket(pAddr->family, SOCK_DGRAM, pAddr->protocol);
    if (pUdpSEp->sockFd < 0) {
        int errnum;
        errnum = errnoGet();
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "SOME-IP - client endpoint TCP socket create error [%d:%s]", errnum, strerror(errnum));
        return ERROR;
    }

    lReuse = 1;
    if (setsockopt(pUdpSEp->sockFd, SOL_SOCKET, SO_REUSEADDR, (void*)&lReuse, sizeof(lReuse)) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - endpoint UDP socket can not set reuse address - "
            "error %d",
            errnoGet());
        (void)close(pUdpSEp->sockFd);
        return ERROR;
    }
    if (setsockopt(pUdpSEp->sockFd, SOL_SOCKET, SO_REUSEPORT, (void*)&lReuse, sizeof(lReuse)) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME-IP - endpoint UDP socket can not set reuse port - "
            "error %d",
            errnoGet());
        (void)close(pUdpSEp->sockFd);
        return ERROR;
    }

    if (bind(pUdpSEp->sockFd, &pAddr->addr, (socklen_t)pAddr->addrlen) < 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME-IP - endpoint UDP socket can not bind %d", errnoGet());
        (void)close(pUdpSEp->sockFd);
        return ERROR;
    }

    if (pUdpSEp->mcast) {
        loop = 0; /* disable loopback */
        if (setsockopt(pUdpSEp->sockFd, IPPROTO_IP, IP_MULTICAST_LOOP, (char*)&loop, sizeof(loop)) < 0)

        {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "SOME-IP - endpoint UDP socket can not disable loopback"
                " - error %d",
                errnoGet());
            (void)close(pUdpSEp->sockFd);
            return ERROR;
        }

        if (pAddr->family == AF_INET) {
            ifAddr = ((struct sockaddr_in*)&pUdpSEp->lAddr.addr)->sin_addr;
            if (setsockopt(pUdpSEp->sockFd, IPPROTO_IP, IP_MULTICAST_IF, &ifAddr, sizeof(struct in_addr)) < 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "SOME-IP - "
                    "endpoint UDP IPv4 socket can not set multicast"
                    " iface - error %d",
                    errnoGet());
                (void)close(pUdpSEp->sockFd);
                return ERROR;
            }

            /* join multicast group for receiving on specified interface */

            imr.imr_multiaddr = ((struct sockaddr_in*)&pUdpSEp->mAddr.addr)->sin_addr;
            imr.imr_interface = ((struct sockaddr_in*)&pUdpSEp->lAddr.addr)->sin_addr;
            if (setsockopt(pUdpSEp->sockFd, IPPROTO_IP, IP_ADD_MEMBERSHIP, &imr, sizeof(struct ip_mreq)) < 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "SOME-IP - endpoint UDP socket can not add "
                    "multicast membership , errno: %d",
                    errnoGet());
                (void)close(pUdpSEp->sockFd);
                return ERROR;
            }
        } else if (pAddr->family == AF_INET6) {
            unsigned int ifidx = ((struct sockaddr_in6*)&pUdpSEp->lAddr.addr)->sin6_scope_id;
            if (setsockopt(pUdpSEp->sockFd, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifidx, sizeof(ifidx)) < 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "SOME-IP - endpoint UDP IPv6 socket can not set"
                    " multicast iface, errno: %d",
                    errnoGet());
                (void)close(pUdpSEp->sockFd);
                return ERROR;
            }

            /* join multicast group for receiving on specified interface */

            ((struct sockaddr_in6*)&pUdpSEp->lAddr.addr)->sin6_scope_id = ADR_LINK_LOCAL_SCOPE;

            imr6.ipv6mr_multiaddr = ((struct sockaddr_in6*)&pUdpSEp->mAddr.addr)->sin6_addr;
            imr6.ipv6mr_interface = ((struct sockaddr_in6*)&pUdpSEp->lAddr.addr)->sin6_scope_id;

            if (setsockopt(pUdpSEp->sockFd, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &imr6, sizeof(struct ipv6_mreq)) < 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "SOME-IP - endpoint UDP socket can not add "
                    "multicast membership errno: %d",
                    errnoGet());
                (void)close(pUdpSEp->sockFd);
                return ERROR;
            }
        }
    }

    pUdpSEp->lAddr = *pAddr; /* save listening address for later references */

    pUdpSEp->receiver_running = TRUE;

    return OK;
}

/*******************************************************************************
 *
 * udpServerEndpointSend - send data on UDP server endpoint
 *
 * This routine sends on UDP socket to the UDP server.
 *
 * RETURNS: N/A
 */

STATUS udpServerEndpointSend(UDP_SRV_EPOINT* pUdpSEp, uint8_t* pData, uint32_t length)
{
    ssize_t bytesSent;

    bytesSent
        = sendto(pUdpSEp->sockFd, pData, length, 0, &pUdpSEp->pToAddr->addr, (socklen_t)pUdpSEp->pToAddr->addrlen);

    if (bytesSent < (ssize_t)length) {
        if (bytesSent == -1) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send %s of length %d on socket file "
                "descriptor %d, errno %d!",
                (char*)pData,
                length,
                pUdpSEp->sockFd,
                errnoGet());
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Couldn't send %s of length %d on socket file "
                "descriptor %d, nr of bytes sent %ld!",
                (char*)pData,
                length,
                pUdpSEp->sockFd,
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
 * saHandle - signal action handle
 *
 * This routine is used to register a signal action.
 *
 * RETURNS: N/A
 */

LOCAL void saHandle(int unused)
{
    (void)unused;

    return;
}

/*******************************************************************************
 *
 * udpServerEndpointListen - listen on server end point
 *
 * This routine tries to read on socket. In case some data is received it will be
 * passed to the configured callback routine.
 *
 * RETURNS: N/A
 */

void udpServerEndpointListen(UDP_SRV_EPOINT* pUdpSEp)
{
    struct sockaddr_storage from;
    socklen_t fromLen;
    uint8_t* pBuf;
    struct sigaction sa;

    sa.sa_handler = saHandle;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGUSR1, &sa, NULL);

    pBuf = malloc(SOMEIP_MSG_LEN_MAX);

    if (pBuf == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "udpServerEndPoint: could not malloc buffer");
        return;
    }

    while (pUdpSEp->receiver_running) {
        memset(pBuf, '\0', SOMEIP_SD_MAX_UDP_PAYLOAD);
        fromLen = sizeof(struct sockaddr_storage);
        int len;
        len = (int)recvfrom(pUdpSEp->sockFd, pBuf, SOMEIP_SD_MAX_UDP_PAYLOAD, 0, (struct sockaddr*)&from, &fromLen);

        if (len > 0) /* there is data to process */
        {
            SOMEIP_DBG(SOMEIP_DBG_RX,
                "udpServerEndPoint: new message from "
                "client -> call receive callback");

            pUdpSEp->fromAddr.addr = *((struct sockaddr*)&from);
            pUdpSEp->fromAddr.addrlen = fromLen;
            pUdpSEp->fromAddr.family = from.ss_family;
            pUdpSEp->pRcvCbk(pUdpSEp, pBuf, len);
        } else if (len == 0) {
            SOMEIP_LOG(SOMEIP_LOG_INFO,
                "udpServerEndPoint: socket closed, finish "
                "listening");
            free(pBuf);
            (void)close(pUdpSEp->sockFd);
            return;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "udpServerEndPoint: socket receive error %d ", errnoGet());
            free(pBuf);
            (void)close(pUdpSEp->sockFd);
            udpServerEndpointDelete(pUdpSEp);
            return;
        }
    }
    free(pBuf);
    (void)close(pUdpSEp->sockFd);
    return;
}

/*******************************************************************************
 *
 * udpSrvEpLstnThrd - listen thread function
 *
 * This routine is used a entry point in the listening thread.
 *
 * RETURNS: NULL
 */

void* udpSrvEpLstnThrd(void* pUserArgs)
{
    UDP_SRV_EPOINT* pUdpSEp = (UDP_SRV_EPOINT*)pUserArgs;
    udpServerEndpointListen(pUdpSEp);
    return NULL;
}

/*******************************************************************************
 *
 * udpServerEndpointStop - stop server endpoint
 *
 * This routine is to stop UDP server endpoint
 *
 * RETURNS: N/A
 */

void udpServerEndpointStop(UDP_SRV_EPOINT* pUdpSEp)
{
    pUdpSEp->receiver_running = FALSE;
    (void)shutdown(pUdpSEp->sockFd, SHUT_RDWR);
    return;
}
