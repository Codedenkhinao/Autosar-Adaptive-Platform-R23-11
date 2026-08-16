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

#define _GNU_SOURCE /* declaration of function ‘pthread_setname_np’ */

#include <ctype.h>
#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <assert.h>

#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>

static inline int BYTES_ADDED(int len)
{
    return (len > 0) ? len : 0;
}

/*******************************************************************************
 *
 * someipGetAddrInfo - convert address user format to ADDR_INFO
 *
 * This routine is used to convert an IP address from user format to the internal
 * addr info.
 *
 * RETURNS: STATUS
 *  - ERROR - can not convert - getaddrinfo() returns val != 0
 *  - OK - operation succeeded
 */

STATUS someipGetAddrInfo(const char* pAddrStr, uint16_t port, int socktype, ADDR_INFO* pAddrInfo)
{
    int rc;
    struct addrinfo hints;
    struct addrinfo* res;
    char portStr[PORT_BUFFER_SIZE];

    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_UNSPEC; /* Allow IPv4 or IPv6 */
    hints.ai_socktype = socktype;
    snprintf(portStr, PORT_BUFFER_SIZE, "%d", port);
    rc = getaddrinfo(pAddrStr, portStr, &hints, &res);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo (%s: %d)", gai_strerror(rc), rc);
        return ERROR;
    }

    SAVE_ADDR_INFO(pAddrInfo, res);
    freeaddrinfo(res);

    return OK;
}

/*******************************************************************************
 *
 * someipGetIpStr - convert sockaddr format to user format
 *
 * This routine is used to convert an IP address from sockaddr format to user
 * format.
 *
 * RETURNS:
 *  - NULL - target buffer not supplied by the caller or unknown address family
 *  - pointer to the result user format
 */

char* someipGetIpStr(const struct sockaddr* pSa, char* pStr, size_t maxlen)
{
    if (NULL == pStr) {
        return NULL;
    }

    switch (pSa->sa_family) {
    case AF_INET: {
        const char* name = inet_ntop(AF_INET, &(((const struct sockaddr_in*)pSa)->sin_addr), pStr, (socklen_t)maxlen);
        if (name == NULL) {
            return NULL;
        }
        break;
    }

    case AF_INET6: {
        const char* name
            = inet_ntop(AF_INET6, &(((const struct sockaddr_in6*)pSa)->sin6_addr), pStr, (socklen_t)maxlen);
        if (name == NULL) {
            return NULL;
        }
        break;
    }

    default:
        strncpy(pStr, SOMEIP_IP_AF_NA, maxlen);
        return NULL;
    }

    return pStr;
}

/*******************************************************************************
 *
 * someipBufferPrint - print buffer content
 *
 * Use this routine to print the content of the specified buffer in the specified
 * format.
 *
 * RETURNS: N/A
 */

void someipBufferPrint(const char* pName, uint8_t* pBuf, uint32_t sz, PRINT_MODE mode)
{
    uint32_t bufPos = 0;
    char fmtStr[SOMEIP_BUF_FMT_SIZE];
    uint32_t i;

    if ((NULL == pBuf) || (0 == sz)) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Print buffer: no input data");
        return;
    }

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Buffer [%s] size [%d]", pName, sz);

    while (bufPos < sz) {
        int fmtPos = 0;
        uint32_t prtPos = 0;
        prtPos = bufPos;
        fmtPos = 0;
        fmtPos += BYTES_ADDED(sprintf(fmtStr, "["));
        for (i = 0; i < SOMEIP_BUF_PRINT_LINE_LEN; i++) {
            if (bufPos < sz) {
                if (PRINT_MODE_DEC == mode) {
                    fmtPos += BYTES_ADDED(sprintf(fmtStr + fmtPos, "%%03d"));
                } else if ((PRINT_MODE_ASC == mode) && isalnum(pBuf[bufPos])) {
                    fmtPos += BYTES_ADDED(sprintf(fmtStr + fmtPos, "%%c"));
                } else /* PRINT_MODE_HEX */
                {
                    fmtPos += BYTES_ADDED(sprintf(fmtStr + fmtPos, "%%02X"));
                }
            } else {
                fmtPos += BYTES_ADDED(sprintf(fmtStr + fmtPos, "]"));
            }

            bufPos++;
            if (((SOMEIP_BUF_PRINT_LINE_LEN - 1) == i) || (bufPos == sz)) {
                fmtPos += BYTES_ADDED(sprintf(fmtStr + fmtPos, "]"));
                break;
            } else {
                fmtPos += BYTES_ADDED(sprintf(fmtStr + fmtPos, ":"));
            }
        }

        SOMEIP_LOG(SOMEIP_LOG_DEBUG, fmtStr, pBuf[prtPos], pBuf[prtPos + 1], pBuf[prtPos + 2], pBuf[prtPos + 3]);
    }
}

/*******************************************************************************
 *
 * someipGetEpType - get endpoint type
 *
 * Use this routine to get the user friendly endpoint type.
 *
 * RETURNS: N/A
 */

const char* someipGetEpType(ENDP_TYPE ep)
{
    LOCAL const char* sEpType[3] = {"UDP", "TCP", "LOCAL"};

    return sEpType[ep];
}

/*******************************************************************************
 *
 * someipGetMsgTypeStr - get message type user-friendly format string
 *
 * This is routine is used to map message type into user-friendly format string.
 *
 * RETURNS: N/A
 */

void someipGetMsgTypeStr(MESSAGE_TYPE msgType, char* msgStr)
{
    switch (msgType) {
    case E_REQUEST:
        (void)snprintf(msgStr, SOMEIP_MSG_TYPE_NAME_SIZE, "REQUEST");
        break;
    case E_REQUEST_NO_RETURN:
        (void)snprintf(msgStr, SOMEIP_MSG_TYPE_NAME_SIZE, "REQUEST_NO_RETURN");
        break;
    case E_NOTIFICATION:
        (void)snprintf(msgStr, SOMEIP_MSG_TYPE_NAME_SIZE, "NOTIFICATION");
        break;
    case E_RESPONSE:
        (void)snprintf(msgStr, SOMEIP_MSG_TYPE_NAME_SIZE, "RESPONSE");
        break;
    case E_ERROR:
        (void)snprintf(msgStr, SOMEIP_MSG_TYPE_NAME_SIZE, "ERROR");
        break;
    default:
        (void)snprintf(msgStr, SOMEIP_MSG_TYPE_NAME_SIZE, "UNSUPPORTED");
        break;
    }
}

/*******************************************************************************
 *
 * someipThreadCreate - create a new named pthread
 *
 * This routine creates a thread and will try to set a thead name.
 *
 * Platform limitations:
 * Linux:
 *   - The length of the <name> string must not exceed 16 characters.
 *
 * RETURNS: pthread_create() return value
 */

int someipThreadCreate(pthread_t* thread, void* (*startRoutine)(void*), void* arg, const char* name)
{
    int status;
    pthread_attr_t* pAttr;
    pAttr = NULL;

    status = pthread_create(thread, pAttr, startRoutine, arg);
    if (status != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "pthread_create fail (errno = %d)", status);
    }

    if (status == 0 && name != NULL) {
        int rc = pthread_setname_np(*thread, name);
        if (rc != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "pthread_setname_np to %s fail (errno = %d)", name, rc);
        }
    }

    return status;
}

/*******************************************************************************
 *
 * Add the given number of milliseconds to a struct timespec.
 *
 * RETURNS: 0 on success, -1 on error
 */

// POSIX.1 states that timespec::tv_nsec is a signed long, and timespec::tv_sec is a time_t, which is defined to be
// "a signed value". Now, C99 seems to allow time_t to be a non-integer value, even a complex one (though POSIX
// disallows the latter), but we're content with assuming an integer type for now.
STATIC_ASSERT((time_t)0.2 == (time_t)0.4, time_t_must_be_an_integer_type);

#define BITS_PER_CHAR 8

// Minimum value that a time_t variable can take
#ifndef TIME_T_MIN
#    define TIME_T_MIN (0 < (time_t)-1 ? (time_t)0 : ~(time_t)0 << (sizeof(time_t) * BITS_PER_CHAR - 1))
#endif

#ifndef TIME_T_MAX
#    define TIME_T_MAX (~(time_t)0 - TIME_T_MIN)
#endif

int timespec_add_ms(struct timespec* ts, long milliseconds)
{
    // Only positive values are currently implemented.
    assert(milliseconds >= 0);

    // Avoid overflow of 'ts->tv_nsec', which might be only 32-bit wide, by reducing 'milliseconds' to a manageable
    // scale first.
    long seconds = 0;
    if (milliseconds >= 1000) {
        seconds = (milliseconds / 1000);
        milliseconds -= (seconds * 1000);
        if (TIME_T_MAX - ts->tv_sec < seconds) {
            errno = EOVERFLOW;
            return -1;
        }
        ts->tv_sec += seconds;
    }
    ts->tv_nsec += milliseconds * 1000 * 1000;
    if (ts->tv_nsec >= 1000 * 1000 * 1000) {
        if (TIME_T_MAX - ts->tv_sec < 1) {
            // Roll back any changes that have been done to 'ts'.
            ts->tv_nsec -= (milliseconds * 1000 * 1000);
            ts->tv_sec -= seconds;
            errno = EOVERFLOW;
            return -1;
        }
        ts->tv_nsec -= 1000 * 1000 * 1000;
        ts->tv_sec += 1;
    }
    return 0;
}
