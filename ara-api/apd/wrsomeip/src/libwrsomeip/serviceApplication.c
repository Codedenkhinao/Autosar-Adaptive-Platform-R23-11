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

#include <stdio.h>
#include <stdlib.h> /* for dynamic memory management */
#include <string.h>
#include <pthread.h>
#include <mqueue.h>
#include <signal.h>
#include <time.h>
#include <arpa/inet.h>
#include <netdb.h>

#include <wrsomeip/wrsomeip.h>
#include <wrsomeip/someipService.h>
#include <wrsomeip/serviceApplication.h>
#include <wrsomeip/tcpClientEndpoint.h>
#include <wrsomeip/tcpServerEndpoint.h>
#include <wrsomeip/udpClientEndpoint.h>
#include <wrsomeip/udpServerEndpoint.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>
#include <secoc_wrapper.h>
#include "ara/com/e2e/profile_wrap.h"

/* defines */

#ifdef SOMEIP_SA_DBG_ON

#    define SOMEIP_DBG_INIT 0x00000001
#    define SOMEIP_DBG_LOCAL_COM 0x00000002
#    define SOMEIP_DBG_TX 0x00000004
#    define SOMEIP_DBG_RX 0x00000008
#    define SOMEIP_DBG_MSG 0x00000010
#    define SOMEIP_DBG_LOCAL_COM_BUF 0x00000020
#    define SOMEIP_DBG_SERV 0x00000040
#    define SOMEIP_DBG_SEND 0x00000080
#    define SOMEIP_DBG_NOTIF 0x00000100
#    define SOMEIP_DBG_CBK 0x00000200
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t servAppDbgMask = SOMEIP_DBG_INIT | SOMEIP_DBG_LOCAL_COM | SOMEIP_DBG_TX | SOMEIP_DBG_RX | SOMEIP_DBG_MSG
    | SOMEIP_DBG_SERV | SOMEIP_DBG_SEND | SOMEIP_DBG_NOTIF | SOMEIP_DBG_CBK | SOMEIP_DBG_OFF;

#    define SOMEIP_DBG(mask, string, ...)                                   \
        if ((servAppDbgMask & mask) != SOMEIP_DBG_OFF) {                    \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, string, ##__VA_ARGS__); \
        }
#    define isDbg(mask) (servAppDbgMask & mask)
#else
#    define SOMEIP_DBG(mask, string, ...)
#    define isDbg(mask) FALSE
#endif /* SOMEIP_RM_DBG_ON */

/* globals */

uint16_t lPortClosedService;

/* forward declarations */

LOCAL void servAppLclRcvCbk(void* pSrvAppParam, uint8_t* pData, uint32_t length);
LOCAL void servAppSdSeMsgProc(SERVICE_APPLICATION* pSa,
    SERV_ENTRY* pSe,
    ADDR_INFO* pSrvAddr,
    CLIENT clnt,
    ENDP_TYPE loc);
LOCAL void servAppSdEvgrMsgProc(SERVICE_APPLICATION* pSa,
    EVGR_ENTRY* pEvgrEn,
    ADDR_INFO* pAddr,
    CLIENT clnt,
    ENDP_TYPE loc);
LOCAL SA_MSG_CBK_NODE* servAppFindMsgCbkNode(SA_MSG_CBK_LST* pCbkLst,
    SERVICE service,
    INSTANCE instance,
    METHOD method);
LOCAL SA_AVL_CBK_NODE* servAppFindAvlCbkNode(SA_AVL_CBK_LST* pCbkLst, SERVICE service, INSTANCE instance);
LOCAL SA_SUB_CBK_NODE* servAppFindSubCbkNode(SA_SUB_CBK_LST* pCbkLst, SERVICE service, INSTANCE instance, EVGR evgr);
LOCAL void servAppRmNotifFillHeader(SERVICE_APPLICATION* pSa, SOMEIP_HEADER* pHdr);
LOCAL uint32_t servAppRmNotifFillServEntry(SRVC_NODE* pSn, LCL_CMD cmd, uint8_t* pPos);
LOCAL uint32_t
servAppRmNotifFillEvGrEntry(SRVC_NODE* pSn, LCL_CMD cmd, uint8_t* pPos, EVGR_ENTRY* pEe, SUBS_CLNT* pSubInfo);
LOCAL uint32_t servAppRmNotifFillOptionIp(SRVC_NODE* pSn, uint8_t* pPos, SD_NUMBER_OPTION_1* pOpNo);
LOCAL uint32_t servAppRmNotifFillOption(SRVC_NODE* pSn, LCL_CMD cmd, SERV_ENTRY* pSe, uint8_t* pPos);
LOCAL uint32_t servAppRmNotifFillSubEp(SRVC_NODE* pSn, uint8_t* pPos, SUBS_CLNT* pSubInfo, SD_NUMBER_OPTION_1* pOpNo);
LOCAL STATUS servAppNotifyRouterMan(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, LCL_CMD cmd, void* par1, void* par2);
LOCAL STATUS servAppMsgProcSdSrvEn(SERVICE_APPLICATION* pSa, uint8_t* pData, uint32_t len);
LOCAL STATUS servAppMsgProcSdEvGrEn(SERVICE_APPLICATION* pSa, uint8_t* pData, uint32_t len);
LOCAL void servAppMsgProcSd(SERVICE_APPLICATION* pSa, uint8_t* pData, uint32_t len);
LOCAL void servAppHndCbkAvail(SRVC_NODE* pSn, SERV_ENTRY* pSe, BOOL isAvail);
LOCAL void servAppHndCbkMsg(SRVC_NODE* pSn, SOMEIP_MESSAGE* pMsg);
LOCAL void servAppHndCbkSub(SRVC_NODE* pSn, SERVICE serv, INSTANCE instance, EVGR evgr, SUBS_STATE subSt);
LOCAL void servAppClearMsgHnds(SERVICE_APPLICATION* pSa);
LOCAL void servAppClearAvailHnds(SERVICE_APPLICATION* pSa);
LOCAL STATUS servAppSendGroupEvent(SRVC_NODE* pSn, EVGR_NODE* pEvGrN, LCL_CMD cmd);
LOCAL STATUS servAppClntCheckServSub(SRVC_NODE* pSn, BOOL isAvail);
LOCAL STATUS
servAppServRegSubClient(SRVC_NODE* pSn, EVGR_NODE* pEgn, ADDR_INFO* pAddr, CLIENT clnt, ENDP_TYPE loc, EVGR_ENTRY* pEe);
LOCAL STATUS servAppEvSet(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, EV_NODE* pEvn, SOMEIP_PAYLOAD* pPld);

#ifdef SOMEIP_REM_SVC_MON
LOCAL void servAppAlivePingInit(SERVICE_APPLICATION* pSa);
LOCAL void servAppAlivePingRelease(SERVICE_APPLICATION* pSa);
#endif

#if SOMEIP_USE_RM_COM /* RouterManager as proxy */
LOCAL STATUS servAppSendProxy(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsg);
LOCAL uint32_t servAppRmNotifFillEvHnd(LCL_CMD cmd, uint8_t* pPos, LCL_EV_HND* pEvHnd, SOMEIP_MESSAGE* pMsg);
#else
LOCAL STATUS servAppEvSend(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, EV_NODE* pEvn);
LOCAL STATUS
servAppEvSendToSub(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, EV_NODE* pEvn, EVGR_NODE* pEgn, SUBS_NODE* pSbn);
LOCAL STATUS servAppServEpSend(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn);
LOCAL STATUS servAppClntEpSend(SERVICE_APPLICATION* pSarvApp, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn);
#endif /* SOMEIP_USE_RM_COM */

/*******************************************************************************
 *
 * servAppLclRcvCbk - message received handler
 *
 * This routine is used to notify message event.
 *
 * RETURNS: N/A
 */

LOCAL void servAppLclRcvCbk(void* pSrvAppParam, uint8_t* pData, uint32_t length)
{
    SERVICE_APPLICATION* pSrvApp;
    SOMEIP_HEADER* pHdr;
    SOMEIP_MESSAGE* pMsg;
    SOMEIP_PAYLOAD* pPld;
    SRVC_NODE* pSrvNode = NULL;
    char msgStr[SOMEIP_MSG_TYPE_NAME_SIZE];
    uint8_t* pPos;

    pSrvApp = (SERVICE_APPLICATION*)pSrvAppParam;

    pPos = pData;

    pHdr = (SOMEIP_HEADER*)pPos;

    if ((pHdr->service == SOMEIP_SD_SERVICE) && (pHdr->method == SOMEIP_SD_METHOD)) /* SD message */
    {
        servAppMsgProcSd(pSrvApp, pPos, length);
    } else /* regular message */
    {
        someipGetMsgTypeStr(pHdr->msgType, msgStr);

        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "Received [%s] message from Client [0x%04X] for a "
            "Service [0x%04X:0x%04X] Method [0x%04X] with len [%d]",
            msgStr,
            pHdr->client,
            pHdr->service,
            pHdr->instance,
            pHdr->method,
            length);

        pSrvNode = svcFindService(pSrvApp->pSvc, pHdr->service, pHdr->instance, SRV_ANY);
        if (NULL == pSrvNode) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG,
                "The [%s] message from Client [%#04x] is for a"
                " Service [0x%04X:0x%04X] Method [0x%04X] "
                "which is not OFFERED!",
                msgStr,
                pHdr->client,
                pHdr->service,
                pHdr->instance,
                pHdr->method);
            return;
        }

        pMsg = someipCreateRecvMsg(pPos, length);
        if (pMsg == NULL) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not alloc memory for received message");
            return;
        }
        pPld = someipPayloadNew(pPos + sizeof(SOMEIP_HEADER), length - sizeof(SOMEIP_HEADER));
        if (pPld == NULL) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not alloc memory for received message");
            someipMessageDelete(pMsg, RCV_MSG);
            return;
        }
        pMsg->pPld = pPld;
        pMsg->isLoc = TRUE;
        memcpy(pMsg->pHdr, pHdr, sizeof(SOMEIP_HEADER));

        servAppHndCbkMsg(pSrvNode, pMsg);
        someipMessageDelete(pMsg, RCV_MSG);
        someipPayloadDelete(pPld);
    }
}

/*******************************************************************************
 *
 * servAppSDSeMsgProc - process service discovery service entry message
 *
 * This function is used to process service discovery service entry requests.
 * When requesting a service instance, an offer is expected to be received with a
 * TTL != 0. A client endpoint is attached to the requesting service, then it
 * checks if there is any pending subscription.
 * A received offer with a TTL = 0 means the service is not available anymore and
 * cleanup is required for that specific service instance.
 * For both cases, an availability callback is issued to the user application.
 *
 * RETURNS: N/A
 */

LOCAL void servAppSdSeMsgProc(SERVICE_APPLICATION* pSa,
    SERV_ENTRY* pSe,
    ADDR_INFO* pSrvAddr,
    CLIENT clnt,
    ENDP_TYPE loc)
{
    SRVC_NODE* pSn;
    STATUS rc;

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "WRSOMEIP -> Service App SD");

    switch (pSe->type) {
    case SD_EN_OFFER_SERV:
        pSn = svcFindService(pSa->pSvc, pSe->service, pSe->instance, SRV_FIND);
        if (NULL == pSn) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG,
                "No Service [0x%04X:0x%04X] found in the find "
                "list! RM is wrong?",
                pSe->service,
                pSe->instance);
            return;
        }

        if (SOMEIP_SD_TTL_EXP != pSe->ttl) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG,
                "Found Client [%#04x] with Service [0x%04X:0x%04X]",
                clnt,
                pSe->service,
                pSe->instance);

            pSn->majVer = pSe->majVer;
            pSn->minVer = pSe->minVer;
            pSn->protocol = pSrvAddr->protocol;

#if SOMEIP_USE_RM_COM
            /* client endpoint is created in RouterManager if needed */

            (void)loc;
            rc = svcServNodeClntEpAttach(pSn, pSrvAddr, clnt, ENDP_PROXY);
#else
            rc = svcServNodeClntEpAttach(pSn, pSrvAddr, clnt, loc);
#endif

            if (rc != OK) {
                SOMEIP_LOG(SOMEIP_LOG_DEBUG,
                    "Could not attach client endpoint for Service "
                    "[0x%04X:0x%04X]",
                    pSe->service,
                    pSe->instance);
                return;
            }

            pSn->avail = TRUE;
            rc = servAppClntCheckServSub(pSn, TRUE);

            servAppHndCbkAvail(pSn, pSe, TRUE);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Service [0x%04X:0x%04X] is not OFFERED anymore", pSe->service, pSe->instance);

            servAppHndCbkAvail(pSn, pSe, FALSE);
#if SOMEIP_USE_RM_COM
            /* client endpoint is detached in RouterManager */
#else
            svcServNodeClntEpDettach(pSn);
#endif
            pSn->avail = FALSE;
        }
        break;
    case SD_EN_FIND_SERV:
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "No FIND should have arrived from Client [%#04x] with "
            "Service [%#04x] Instance [%#04x].",
            clnt,
            pSe->service,
            pSe->instance);
        break;
    default:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Unknown SD message type received: [0x%04x]", pSe->type);
        break;
    }
}

/*******************************************************************************
 *
 * servAppSdEvgrMsgProc - process service discovery eventgroup messages
 *
 * This function is used to process SD Event Groups messages requests.
 *
 * RETURNS: N/A
 */

LOCAL void servAppSdEvgrMsgProc(SERVICE_APPLICATION* pSa,
    EVGR_ENTRY* pEvgrEn,
    ADDR_INFO* pAddr,
    CLIENT clnt,
    ENDP_TYPE loc)
{
    SRVC_NODE* pSn;
    EVGR_NODE* pEgn; /* offered event group */
    char addrStr[SOMEIP_IP_ADR_STR_LEN] = "";
    uint16_t port;

    pSn = svcFindService(pSa->pSvc, pEvgrEn->service, pEvgrEn->instance, SRV_ANY);
    if (NULL == pSn) {
        SOMEIP_LOG(
            SOMEIP_LOG_DEBUG, "No event group service [0x%04X:0x%04x] found", pEvgrEn->service, pEvgrEn->instance);
        return;
    }

    if (NULL != pAddr) {
        (void)someipGetIpStr(&pAddr->addr, addrStr, SOMEIP_IP_ADR_STR_LEN);
        port = ntohs(((struct sockaddr_in*)&pAddr->addr)->sin_port);
    } else {
        (void)snprintf(addrStr, SOMEIP_IP_ADR_STR_LEN, "N/A");
        port = 0;
    }

    pEgn = svcFindEvgrNode(&pSn->evGrList, pEvgrEn->evgr);

    SOMEIP_DBG(
        SOMEIP_DBG_NOTIF, "SD-EVGR [%d] from client [0x%04X] endpoint [%s:0x%04X]", pEvgrEn->type, clnt, addrStr, port);
    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "  SD-EVGR to evgr [0x%04X] with service [0x%04X:0x%04X] ttl "
        "[%d].",
        pEvgrEn->evgr,
        pEvgrEn->service,
        pEvgrEn->instance,
        pEvgrEn->ttl);
#ifndef SOMEIP_SA_DBG_ON
    (void)port;
#endif

    switch (pEvgrEn->type) {
    case SD_EN_SUB_EVGRP:
        if (pEgn == NULL) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "EventGroup [0x%04x] not found in Service "
                "[0x%04X:0x%04X]",
                pEvgrEn->evgr,
                pEvgrEn->service,
                pEvgrEn->instance);

            (void)servAppServRegSubClient(pSn, NULL, pAddr, clnt, loc, pEvgrEn);
            servAppHndCbkSub(pSn, pEvgrEn->service, pEvgrEn->instance, pEvgrEn->evgr, SUBS_STATE_NACK);
            return;
        }

        /* handle UNSUBSCRIBE response TTL = 0 */

        if (SOMEIP_SD_TTL_EXP == pEvgrEn->ttl) {
            pEgn->pInfo->state = SUBS_STATE_NACK;
        } else {
            pEgn->pInfo->state = SUBS_STATE_ACK;
        }

        (void)servAppServRegSubClient(pSn, pEgn, pAddr, clnt, loc, pEvgrEn);
        servAppHndCbkSub(pSn, pEvgrEn->service, pEvgrEn->instance, pEvgrEn->evgr, pEgn->pInfo->state);
        break;
    case SD_EN_SUB_EVGRP_ACK:
        if (pEgn == NULL) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "EventGroup [0x%04x] not found in Service "
                "[0x%04X:0x%04X]",
                pEvgrEn->evgr,
                pEvgrEn->service,
                pEvgrEn->instance);
            return;
        }

        if (SOMEIP_SD_TTL_EXP == pEvgrEn->ttl) {
            pEgn->pInfo->state = SUBS_STATE_NACK;
        } else {
            pEgn->pInfo->state = SUBS_STATE_ACK;
        }
        servAppHndCbkSub(pSn, pEvgrEn->service, pEvgrEn->instance, pEvgrEn->evgr, pEgn->pInfo->state);

        break;
    default:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Unknown SD Evgr message type received: [0x%04x]", pEvgrEn->type);
        break;
    }
}

/*******************************************************************************
 *
 * servAppNew - allocate new service application
 *
 * This routine allocates and initializes a new serice application.
 *
 * The application name is used to identify the application. It is either
 * set explicitely when the application object is created or configured by
 * the environment variable WRSOMEIP_ENV_APP_NAME when pAppName set to NULL
 *
 * Note: A user application can use several wrsomeip application objects in
 * parallel. The application names must be set explicitly in this case
 * because WRSOMEIP_ENV_APP_NAME only allows to specify a single name.
 *
 * RETURNS: pointer to the new service application
 *          NULL if it can't alloc memory

/// secoc initialization reads all configurations related to secoc
/// @uptrace{SWS_CM_90108, 0fc875e678e5a954f436816cdbb704d85fc8369c}
/// @uptrace{SWS_CM_90109, 68728c6f41d544102e3bdc535b15513a4254ba84}
/// @uptrace{SWS_CM_90115, 4eeb785ab972517753d1ae018f96ad437078648b}
/// @uptrace{SWS_CM_90116, 684061cdce3c780a27a2e99ddd6754274b55c152}
/// @uptrace{SWS_CM_90110, baf76b02452d767caace6295e2189415e7a1caf6}

 */

SERVICE_APPLICATION* servAppNew(const char* pAppName)
{
    SERVICE_APPLICATION* pSa;
    STATUS retVal;
    const char* pCfgPath;
    SOMEIP_CONFIGURATION* pCfg;

    pSa = (SERVICE_APPLICATION*)malloc(sizeof(SERVICE_APPLICATION));
    if (pSa == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc memory for service app, errno %d.", errnoGet());
        return NULL;
    }

    memset(pSa, 0, sizeof(SERVICE_APPLICATION));

    pSa->pSvc = someipSvcNew(TRUE);
    if (NULL == pSa->pSvc) {
        free(pSa);
        return NULL;
    }
    pSa->pSvc->pCbkMsg = servAppHndCbkMsg;
    pSa->pSvc->pParent = pSa;

    pCfgPath = getenv(WRSOMEIP_ENV_CONFIG_PATH);
    if (pCfgPath == NULL) /* load default path */
    {
        pCfgPath = SOMEIP_CFG_FILE_PATH_DEF;
        SOMEIP_LOG(SOMEIP_LOG_WARN,
            "WRSOMEIP - no configuration file is provided. Using "
            "default configuration file: [%s]",
            SOMEIP_CFG_FILE_PATH_DEF);
    }

    /* load configuration from file */

    pCfg = &pSa->pSvc->cfg;
    retVal = someipLoadConfiguration(pCfg, pCfgPath);
    if (OK != retVal) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Valid JSON configuration needed.");
        someipSvcDelete(pSa->pSvc);
        free(pSa);
        return NULL;
    }

    /* default is the first one, then search based on app name */

    pSa->pSvc->clntId = (CLIENT)pSa->pSvc->cfg.pApplications[0].id;

    /* load WRSOMEIP_ENV_APP_NAME env in case empty name in creating application instance*/

    if (pAppName == NULL) {
        pAppName = getenv(WRSOMEIP_ENV_APP_NAME);
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Get application name from WRSOMEIP_ENV_APP_NAME env : %s", pAppName);
    }

    if (pAppName != NULL) {
        size_t i;
        for (i = 0; i < pCfg->nrApps; i++) {
            if (strncmp(pCfg->pApplications[i].pName,
                    pAppName,
                    strlen(pCfg->pApplications[i].pName) > strlen(pAppName) ? strlen(pAppName)
                                                                            : strlen(pCfg->pApplications[i].pName))
                == 0) {
                pSa->pSvc->clntId = (CLIENT)pCfg->pApplications[i].id;
                break;
            }
        }
    }
    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "My application name is \"%s\" found client ID 0x%04X", pAppName, pSa->pSvc->clntId);

    someipLoggerRegApp(pSa->pSvc->clntId);
    someipLoggerRegCtx(pSa->pSvc->clntId);

    /* create local endpoint to the local Router Manager */

    pSa->pLclClntRMEndp = localClientEndpointNew();

    if (pSa->pLclClntRMEndp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc for RM endpoint.");
        someipSvcDelete(pSa->pSvc);
        free(pSa);
        return NULL;
    }

    /* create local endpoint where to listen for all the messages */

    pSa->pLclSrvEndp = localServerEndpointNew();

    if (pSa->pLclSrvEndp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc for local listen endpoint.");
        free(pSa->pLclClntRMEndp);
        someipSvcDelete(pSa->pSvc);
        free(pSa);
        return NULL;
    }

    SLIST_INIT(&pSa->cbkListMsg); /* message callbacks list */
    SLIST_INIT(&pSa->cbkListAvail); /* availability callbacks list */
    SLIST_INIT(&pSa->cbkListSub); /* subscription callbacks list */

    secoc_wrapper_init(pSa);

    return pSa;
}

#ifdef SOMEIP_REM_SVC_MON

/*******************************************************************************
 *
 * servAppAliveTmrHandler - timer expiration callback
 *
 * This routine resets the timer cyclically in order to send alive
 * notifications to the daemon
 *
 * RETURNS: N/A
 */

LOCAL void servAppAliveTmrHandler(SOMEIP_TIMER* pTimer, void* pArg)
{
    SERVICE_APPLICATION* pSa;

    pSa = (SERVICE_APPLICATION*)pArg;
    timerCancel(pTimer);
    pSa->pingCount++;
    servAppNotifyRouterMan(pSa, NULL, LCL_CMD_PING, NULL, NULL);
    timerSetTime(pSa->tmrPing, SOMEIP_PING_PERIOD_MSEC);
}

/*******************************************************************************
 *
 * servAppAlivePingInit - ping timer initialization
 *
 * This routine creates and starts the timer for the ping alive
 * monitoring system
 *
 * RETURNS: N/A
 */

LOCAL void servAppAlivePingInit(SERVICE_APPLICATION* pSa)
{
    pSa->tmrPing = timerCreate();

    if (pSa->tmrPing == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SrvAppTimer: "
            "timerCreate failure");
        return;
    }
    timerConnect(pSa->tmrPing, (SOMEIP_TIMER_CONNECT_FUNC)servAppAliveTmrHandler, (void*)pSa);
    (void)timerSetTime(pSa->tmrPing, SOMEIP_PING_PERIOD_MSEC);
}

/*******************************************************************************
 *
 * servAppAlivePingInit - release ping timer
 *
 * This routine stops and deletes the timer for the ping alive
 * monitoring system
 *
 * RETURNS: N/A
 */

LOCAL void servAppAlivePingRelease(SERVICE_APPLICATION* pSa)
{
    if (pSa->tmrPing != NULL) {
        timerCancel(pSa->tmrPing);
        timerDelete(pSa->tmrPing);
    }
}
#endif /* SOMEIP_REM_SVC_MON */

/*******************************************************************************
 *
 * servAppCreate - create service application
 *
 * This routine initializes the service application by creating communication
 * channels.
 *
 * RETURNS: STATUS
 * - ERROR - could not create local endpoint
 * - OK - operation succeeded
 */

STATUS servAppCreate(SERVICE_APPLICATION* pSa)
{
    STATUS retVal = OK;

    if (pSa == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Parameter is a NULL pointer.");
        return ERROR;
    }

    /* Listen for all the local messages on this socket */

    pSa->pLclSrvEndp->id = pSa->pSvc->clntId;
    pSa->pLclSrvEndp->pItsApp = pSa;
    pSa->pLclSrvEndp->pCbkRtn = servAppLclRcvCbk;

    /* Send all the SD messages on this RM socket */

    pSa->pLclClntRMEndp->id = SOMEIP_ROUTER_LOCAL_SOCKET_ID;

    retVal = localServerEndpointCreate(pSa->pLclSrvEndp);

    if (ERROR == retVal) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create local listen endpoint.");
        localServerEndpointDelete(pSa->pLclSrvEndp);
        localClientEndpointDelete(pSa->pLclClntRMEndp);
        return ERROR;
    }

    retVal = localClientEndpointCreate(pSa->pLclClntRMEndp);

    if (ERROR == retVal) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create local send endpoint to RM.");
        localServerEndpointDelete(pSa->pLclSrvEndp);
        localClientEndpointDelete(pSa->pLclClntRMEndp);
        return ERROR;
    }

    /* init ping timer */

#ifdef SOMEIP_LOC_SVC_MON
    pSa->pingCount = 0;
    servAppAlivePingInit(pSa);
#endif

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SA [0x%04X] service app created", pSa->pSvc->clntId);

    return OK;
}

/*******************************************************************************
 *
 * servAppDelete - delete service application
 *
 * This routine cleans up the existing service application.
 *
 * RETURNS: N/A
 */

void servAppDelete(SERVICE_APPLICATION* pSa)
{
#ifdef SOMEIP_REM_SVC_MON
    servAppAlivePingRelease(pSa);
#endif

    secoc_wrapper_deinit();
    const CLIENT clntId = pSa->pSvc->clntId;

    localClientEndpointDelete(pSa->pLclClntRMEndp);
    localServerEndpointStop(pSa->pLclSrvEndp);

    int pthreadStatus = pthread_join(pSa->threadID, NULL);
    if (pthreadStatus != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "servAppDelete thread join failure with errno %d", pthreadStatus);
    }

    localServerEndpointDelete(pSa->pLclSrvEndp);

    someipSvcDelete(pSa->pSvc);
    servAppClearMsgHnds(pSa);
    servAppClearAvailHnds(pSa);

    someipLoggerUnregCtx(clntId);
    someipLoggerUnregApp(clntId);

    free(pSa);
}

/*******************************************************************************
 *
 * servAppStart - start service application
 *
 * This routine start listening on the server endpoints.
 *
 * RETURNS: N/A
 */

STATUS servAppStart(SERVICE_APPLICATION* pSa)
{
    int tStatus;
    char name[SOMEIP_PTHREAD_NAME_LENGTH];

    (void)snprintf(name, SOMEIP_PTHREAD_NAME_LENGTH, "sa%02x_%02x", pSa->pSvc->clntId, pSa->pLclSrvEndp->id);
    tStatus = someipThreadCreate(&(pSa->threadID), &localServerEndpointListenPThread, (void*)(pSa->pLclSrvEndp), name);

    if (tStatus != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can't create thread, err: %d", tStatus);
        servAppDelete(pSa);
        return ERROR;
    }
    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Spawn tServiceApp with ID : %lu", pSa->threadID);

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SA [0x%04X] service app started", pSa->pSvc->clntId);

    return OK;
}

/*******************************************************************************
 *
 * servAppStop - stop service application
 *
 * This routine stop listening on the server endpoints.
 *
 * RETURNS: N/A
 */

void servAppStop(SERVICE_APPLICATION* pSa)
{
    (void)pSa;

    /* TODO: find a way to stop it
     * pthread_kill
     * pthread_join
     * pthread_cancel
     * pthread_exit
     * */
}

/*******************************************************************************
 *
 * servAppOfferServ - offer service to other communicating partners
 *
 * This routine is used to create service node that offers a service instance,
 * having attached a server endpoint based on the configuration, where it is
 * listening for requests.
 *
 * RETURNS: STATUS
 * - ERROR -cannot create offer service message
 * - OK - operation succeeded
 */

STATUS servAppOfferServ(SERVICE_APPLICATION* pSa,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer)
{
    STATUS rc;
    SRVC_NODE* pSn;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-SA [0x%04X] offer service "
        "[0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_ANY);
    if (pSn != NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] already registered!", serv, inst);
        return OK;
    }

    pSn = svcServNodeCreate(pSa->pSvc, serv, inst, majVer, minVer);
    if (NULL == pSn) {
        return ERROR;
    }

    pSn->srvType = SRV_OFFER;

    if (NULL == pSn->pCfg) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] missing configuration for OFFER", serv, inst);
        svcServNodeRemove(pSn);
        return ERROR;
    }

#if SOMEIP_USE_RM_COM
    /* server endpoint is created in RouterManager */
#else
    rc = svcServNodeSrvEpAttach(pSn);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] can not attach server endpoint", serv, inst);
        svcServNodeDelete(pSn);
        return ERROR;
    }
#endif

    rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_OFFER, NULL, NULL);

    return rc;
}

/*******************************************************************************
 *
 * servAppStopOfferServ - stop offering service instances
 *
 * This routine is used to stop offering a service.
 * - close listening endpoints
 * RETURNS: STATUS
 * - ERROR -cannot stop offering service message
 * - OK - operation succeeded
 */

STATUS servAppStopOfferServ(SERVICE_APPLICATION* pSa,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer)
{
    STATUS rc;
    SRVC_NODE* pSn;

    (void)majVer;
    (void)minVer;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-SA [0x%04X] stop offer service "
        "[0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not present");
        return ERROR;
    }
    SOMEIP_LOG(
        SOMEIP_LOG_DEBUG, "Stopping service offer [0x%04X:0x%04X] of Client 0x%04X", pSn->serv, pSn->inst, pSn->clntId);

    rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_OFFER_STOP, NULL, NULL);
    if (ERROR == rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM STOP OFFER");
        return ERROR;
    }

    svcServNodeRemove(pSn);

    return rc;
}

/*******************************************************************************
 *
 * servAppSend - service application send message
 *
 * This routine is used to send a message to pair service, either locally or over
 * the network.
 * For sending request with not response, set message type to E_REQUEST_NO_RETURN
 * in the message header.
 *
 * RETURNS: STATUS
 * - ERROR -cannot create a request message
 * - OK - operation succeeded

/// @uptrace{SWS_CM_11274, 112ae89542b4d2772cbcd590d9accc14be31b613}
 */

STATUS servAppSend(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsg)
{
    SRVC_NODE* pSn = NULL;
    STATUS rc = OK;
    SERVICE_TYPE srvType;
    uint8_t* pProtectedData = NULL;

    if ((pSa == NULL) || (pMsg == NULL)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "NULL pointer ERROR !");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_SEND,
        "SOME/IP-SA [0x%04X] send message [0x%02X] on "
        "service [0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        pMsg->pHdr->msgType,
        pMsg->pHdr->service,
        pMsg->pHdr->method,
        pMsg->pHdr->instance);

    if (SOMEIP_MSG_IS_REQ_ANY(pMsg)) {
        srvType = SRV_FIND;
    } else {
        srvType = SRV_OFFER;
    }

    pSn = svcFindService(pSa->pSvc, pMsg->pHdr->service, pMsg->pHdr->instance, srvType);

    if (NULL == pSn) {
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] not available", pMsg->pHdr->service, pMsg->pHdr->instance);
        return ERROR;
    }

    if (SOMEIP_MSG_IS_REQ_ANY(pMsg)) {
        pMsg->pHdr->ifaceVer = pSn->majVer;
        pMsg->pHdr->client = pSa->pSvc->clntId;
        if (pSa->pSvc->bSesHnd) /* PRS_SOMEIP_00933 */
        {
            pMsg->pHdr->session = pSa->pSvc->session;
        } else /* PRS_SOMEIP_00932 */
        {
            pMsg->pHdr->session = SOMEIP_SESSION_NA;
        }
    }

    if (pSa->pSvc->cfg._config.e2eEnabled) {
        uint8_t* pBuf;
        pMsg->pHdr->length = SOMEIP_HEADER_DEF_LENGTH + (LENGTH)pMsg->pPld->size + pSa->pSvc->cfg._config.e2eHeader;
        pProtectedData = (uint8_t*)malloc(pSa->pSvc->cfg._config.e2eHeader + pMsg->pPld->size);
        pBuf = malloc(sizeof(SOMEIP_HEADER) + pMsg->pPld->size);
        (void)memcpy(pBuf, pMsg->pHdr, sizeof(SOMEIP_HEADER));
        if (pMsg->pPld->size > 0) {
            (void)memcpy(pBuf + sizeof(SOMEIP_HEADER), pMsg->pPld->pData, pMsg->pPld->size);
        }
        e2e_wrapper_protect(pBuf,
            (uint32_t)(pMsg->pPld->size + sizeof(SOMEIP_HEADER)),
            pSa->pSvc->cfg._config,
            pProtectedData,
            sizeof(SOMEIP_HEADER));
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Payload Protected");
        pMsg->pPld->size += pSa->pSvc->cfg._config.e2eHeader;
        pMsg->pPld->pData = pProtectedData;
        free(pBuf);
    }

    // lets check for security requirement
    SOMEIP_LOG(SOMEIP_LOG_INFO, "ServApp | servAppSend - Check if authentication is needed");
    bool bIsSecured = secoc_is_msg_secured(pMsg->pHdr->service, pMsg->pHdr->method, pSn->pEpn->port);
    if (bIsSecured) {
        /*check if security is needed and update payload accordingly*/
        uint32_t secBufSize = pMsg->pPld->size + secoc_wrapper_getHeaderSize(pMsg->pHdr->service, pMsg->pHdr->method);
        uint8_t* pSecBuf = malloc(secBufSize);
        if (NULL == pSecBuf) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc send buffer");
            return ERROR;
        }
        bool bAuthResult = secoc_wrapper_authenticate(
            pMsg->pHdr->service, pMsg->pHdr->method, pMsg->pPld->pData, pMsg->pPld->size, pSecBuf, &secBufSize);

        if (bAuthResult) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "SECOC | secured pdu created successfully");
            pMsg->pPld->pData = pSecBuf;
            pMsg->pPld->size = secBufSize;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC | Failed to create secured pdu");
            return ERROR;
        }
    }

#if SOMEIP_USE_RM_COM /* send request/response via RouterManager */
    pMsg->pHdr->clientFrom = pMsg->pHdr->client;
    pMsg->pHdr->client = pSa->pSvc->clntId;
    rc = servAppSendProxy(pSa, pMsg);
#else
    if (NULL == pSn->pEpn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "No endpoint!");
        return ERROR;
    }

    if (SRV_FIND == pSn->srvType) {
        rc = servAppClntEpSend(pSa, pMsg, pSn);
    } else if (SRV_OFFER == pSn->srvType) {
        rc = servAppServEpSend(pSa, pMsg, pSn);
        if (rc == E_TIMEOUT) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "TCP timeout");
            return E_TIMEOUT;
        }
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] type unknown", pMsg->pHdr->service, pMsg->pHdr->instance);
        return ERROR;
    }
#endif /* SOMEIP_USE_RM_COM */

    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not send.");
    } else {
        if (pSa->pSvc->bSesHnd) /* PRS_SOMEIP_00934 */
        {
            svcSessionTxInc(pSn);
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * servAppFindMsgCbkNode - find the message callback node in list
 *
 * Walk through the list of callbacks and check if matching with the supplied
 * service id, instance id and method.
 *
 * RETURNS: callback node if found, NULL otherwise
 */

LOCAL SA_MSG_CBK_NODE* servAppFindMsgCbkNode(SA_MSG_CBK_LST* pCbkLst, SERVICE serv, INSTANCE inst, METHOD meth)
{
    SA_MSG_CBK_NODE* pCbkNode = NULL;

    SLIST_FOREACH(pCbkNode, pCbkLst, node)
    {
        if ((pCbkNode->info.serv == serv) && (pCbkNode->info.inst == inst) && (pCbkNode->info.meth == meth)) {
            return pCbkNode;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * servAppRegMsgHnd - register a message handler for a service instance
 *
 * This routine will register a message handler which is called whenever a
 * message is directed to the specified service ID and instance ID.
 *
 * RETURNS: N/A
 */

void servAppRegMsgHnd(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, METHOD meth, SA_CBK_MSG pMsgCbk)
{
    SA_MSG_CBK_NODE* pCbkNode;

    SOMEIP_DBG(SOMEIP_DBG_CBK, "Register message callback for Service [0x%04X:0x%04X:0x%04X]", serv, inst, meth);

    pCbkNode = servAppFindMsgCbkNode(&pSa->cbkListMsg, serv, inst, meth);
    if (pCbkNode != NULL) /* callback already registered, just overwrite it */
    {
        SOMEIP_DBG(SOMEIP_DBG_CBK,
            "Overwrite message callback for Service [0x%04X:0x%04X:"
            "0x%04X]",
            serv,
            inst,
            meth);
        pCbkNode->info.pCbk = pMsgCbk;
        return;
    }

    pCbkNode = malloc(sizeof(SA_MSG_CBK_NODE));
    if (pCbkNode == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc for message callback node");
        return;
    }

    SLIST_NEXT(pCbkNode, node) = NULL;
    pCbkNode->info.serv = serv;
    pCbkNode->info.inst = inst;
    pCbkNode->info.meth = meth;
    pCbkNode->info.pCbk = pMsgCbk;
    SLIST_INSERT_HEAD(&pSa->cbkListMsg, pCbkNode, node);
}

/*******************************************************************************
 *
 * servAppUnregMsgHnd - unregister a message handler
 *
 * This routine unregisters a message handler for specified service, instance and
 * method.
 *
 * RETURNS: N/A
 */

void servAppUnregMsgHnd(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, METHOD meth)
{
    SA_MSG_CBK_NODE* pCbkNode;

    SOMEIP_DBG(SOMEIP_DBG_CBK,
        "Unregister message callback for Service [0x%04X:0x%04X:"
        "0x%04X]",
        serv,
        inst,
        meth);

    pCbkNode = servAppFindMsgCbkNode(&pSa->cbkListMsg, serv, inst, meth);
    if (pCbkNode != NULL) {
        SLIST_REMOVE(&(pSa->cbkListMsg), pCbkNode, saMsgCbkNode, node);
        free(pCbkNode);
    }
}

/*******************************************************************************
 *
 * servAppClearMsgHnds - clear all messages handlers
 *
 * This routine unregisters all messages handlers for specified service
 * application.
 *
 * RETURNS: N/A
 */

LOCAL void servAppClearMsgHnds(SERVICE_APPLICATION* pSa)
{
    SA_MSG_CBK_NODE* pCbkNode;

    while (!SLIST_EMPTY(&(pSa->cbkListMsg))) {
        pCbkNode = SLIST_FIRST(&(pSa->cbkListMsg));
        SLIST_REMOVE_HEAD(&(pSa->cbkListMsg), node);
        free(pCbkNode);
    }
}

/*******************************************************************************
 *
 * servAppFindAvlCbkNode - find the availability callback node in list
 *
 * Walk through the list of callbacks and check if matching with the supplied
 * service id, instance id.
 *
 * RETURNS: callback node if found, NULL otherwise
 */

LOCAL SA_AVL_CBK_NODE* servAppFindAvlCbkNode(SA_AVL_CBK_LST* pCbkLst, SERVICE serv, INSTANCE inst)
{
    SA_AVL_CBK_NODE* pCbkNode = NULL;

    SLIST_FOREACH(pCbkNode, pCbkLst, node)
    {
        if ((pCbkNode->info.serv == serv) && (pCbkNode->info.inst == inst)) {
            return pCbkNode;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * servAppRegAvailHnd - register an availability handler for a service instance
 *
 * This routine will register an availability handler which is called when the
 * service with the service ID and instance ID becomes available or is stopped.
 *
 * This method is used only for the FIND services.
 *
 * RETURNS: N/A
 */

void servAppRegAvailHnd(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, SA_CBK_AVL pAvlCbk)
{
    SA_AVL_CBK_NODE* pCbkNode;

    SOMEIP_DBG(SOMEIP_DBG_CBK, "Register availability callback for Service [0x%04X:0x%04X]", serv, inst);

    pCbkNode = servAppFindAvlCbkNode(&pSa->cbkListAvail, serv, inst);
    if (pCbkNode != NULL) /* callback already registered, just overwrite it */
    {
        SOMEIP_DBG(SOMEIP_DBG_CBK,
            "Overwrite availability callback for Service [0x%04X:"
            "0x%04X]",
            serv,
            inst);
        pCbkNode->info.pCbk = pAvlCbk;
        return;
    }

    pCbkNode = malloc(sizeof(SA_AVL_CBK_NODE));
    if (pCbkNode == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc for availability callback node");
        return;
    }

    SLIST_NEXT(pCbkNode, node) = NULL;
    pCbkNode->info.serv = serv;
    pCbkNode->info.inst = inst;
    pCbkNode->info.pCbk = pAvlCbk;
    SLIST_INSERT_HEAD(&pSa->cbkListAvail, pCbkNode, node);
}

/*******************************************************************************
 *
 * servAppUnregAvailHnd - unregister an availability handler
 *
 * This routine unregisters an availability handler for specified service and
 * instance.
 *
 * RETURNS: N/A
 */

void servAppUnregAvailHnd(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst)
{
    SA_AVL_CBK_NODE* pCbkNode;

    pCbkNode = servAppFindAvlCbkNode(&pSa->cbkListAvail, serv, inst);
    if (pCbkNode != NULL) {
        SLIST_REMOVE(&(pSa->cbkListAvail), pCbkNode, saAvlCbkNode, node);
        free(pCbkNode);
    }
}

/*******************************************************************************
 *
 * servAppClearAvailHnds - clear all availability handlers
 *
 * This routine unregisters all availability handlers for specified service
 * application.
 *
 * RETURNS: N/A
 */

LOCAL void servAppClearAvailHnds(SERVICE_APPLICATION* pSa)
{
    SA_AVL_CBK_NODE* pCbkNode;

    while (!SLIST_EMPTY(&(pSa->cbkListAvail))) {
        pCbkNode = SLIST_FIRST(&(pSa->cbkListAvail));
        SLIST_REMOVE_HEAD(&(pSa->cbkListAvail), node);
        free(pCbkNode);
    }
}

/*******************************************************************************
 *
 * servAppFindSubCbkNode - find the subscription callback node in list
 *
 * Walk through the list of callbacks and check if matching with the supplied
 * service id, instance id and event group.
 *
 * RETURNS: callback node if found, NULL otherwise
 */

LOCAL SA_SUB_CBK_NODE* servAppFindSubCbkNode(SA_SUB_CBK_LST* pCbkLst, SERVICE serv, INSTANCE inst, EVGR evgr)
{
    SA_SUB_CBK_NODE* pCbkNode = NULL;

    SLIST_FOREACH(pCbkNode, pCbkLst, node)
    {
        if ((pCbkNode->info.serv == serv) && (pCbkNode->info.inst == inst) && (pCbkNode->info.evgr == evgr)) {
            return pCbkNode;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * servAppRegSubHnd - register subscription handler
 *
 * This routine will register an subscription handler which is called when the
 * event group is acknowledged on subscription for registered service ID and
 * instance ID.
 *
 * RETURNS: N/A
 */

void servAppRegSubHnd(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVGR evgr, SA_CBK_SUB pSubCbk)
{
    SA_SUB_CBK_NODE* pCbkNode;

    SOMEIP_DBG(SOMEIP_DBG_CBK,
        "Register subscription callback for Service [0x%04X:0x%04X:"
        "0x%04X]",
        serv,
        inst,
        evgr);

    pCbkNode = servAppFindSubCbkNode(&pSa->cbkListSub, serv, inst, evgr);
    if (pCbkNode != NULL) /* callback already registered, just overwrite it */
    {
        SOMEIP_DBG(SOMEIP_DBG_CBK,
            "Overwrite subscription callback for Service [0x%04X:"
            "0x%04X:0x%04X]",
            serv,
            inst,
            evgr);
        pCbkNode->info.pCbk = pSubCbk;
        return;
    }

    pCbkNode = malloc(sizeof(SA_SUB_CBK_NODE));
    if (pCbkNode == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc for subscription callback node");
        return;
    }

    SLIST_NEXT(pCbkNode, node) = NULL;
    pCbkNode->info.serv = serv;
    pCbkNode->info.inst = inst;
    pCbkNode->info.evgr = evgr;
    pCbkNode->info.pCbk = pSubCbk;
    SLIST_INSERT_HEAD(&pSa->cbkListSub, pCbkNode, node);
}

/*******************************************************************************
 *
 * servAppUnregSubHnd - unregister an subscription handler
 *
 * This routine unregisters a subscription handler for specified service,
 * instance and event group.
 *
 * RETURNS: N/A
 */

void servAppUnregSubHnd(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVGR evgr)
{
    SA_SUB_CBK_NODE* pCbkNode;

    SOMEIP_DBG(SOMEIP_DBG_CBK,
        "Unregister subscription callback for Service [0x%04X:0x%04X:"
        "0x%04X]",
        serv,
        inst,
        evgr);

    pCbkNode = servAppFindSubCbkNode(&pSa->cbkListSub, serv, inst, evgr);
    if (pCbkNode != NULL) {
        SLIST_REMOVE(&(pSa->cbkListSub), pCbkNode, saSubCbkNode, node);
        free(pCbkNode);
    }
}

/*******************************************************************************
 *
 * servAppRmNotifFillHeader - fill the header fields for RM notification
 *
 * This routine is used to fill the header needed for notification send to
 * RouterManager
 *
 * RETURNS: N/A
 */

LOCAL void servAppRmNotifFillHeader(SERVICE_APPLICATION* pSa, SOMEIP_HEADER* pHdr)
{
    pHdr->service = SOMEIP_SD_SERVICE;
    pHdr->method = SOMEIP_SD_METHOD;
    pHdr->session = SOMEIP_SESSION_ID_INIT;
    pHdr->client = pSa->pSvc->clntId; /* 0x0000 PRS_SOMEIPSD_00154 */
}

/*******************************************************************************
 *
 * servAppRmNotifFillServEntry - fill service entry in RM notification
 *
 * Fill RM notification buffer with the service entry associated to the service
 * node, depending on the specified command (OFFER/FIND)
 *
 * RETURNS: number of bytes filled inside the notification buffer
 */

LOCAL uint32_t servAppRmNotifFillServEntry(SRVC_NODE* pSn, LCL_CMD cmd, uint8_t* pPos)
{
    SERV_ENTRY* pSe;
    uint32_t sz = 0; /* filled bytes */

    pSe = (SERV_ENTRY*)pPos;
    sz = sizeof(SERV_ENTRY);
    pPos = pPos + sz;

    pSe->ttl = SOMEIP_SD_TTL_EXP;
    switch (cmd) {
    case (LCL_CMD_OFFER):
        pSe->ttl = pSn->pSvc->cfg.sdTtl;
        pSe->type = SD_EN_OFFER_SERV;
        break;
    case (LCL_CMD_OFFER_STOP):
        pSe->type = SD_EN_OFFER_SERV; /* TTL = 0 */
        break;
    case (LCL_CMD_FIND):
        pSe->ttl = pSn->pSvc->cfg.sdTtl;
        pSe->type = SD_EN_FIND_SERV;
        break;
    case (LCL_CMD_FIND_STOP):
        pSe->type = SD_EN_FIND_SERV; /* TTL = 0 */
        break;
    default:
        break;
    }
    pSe->service = pSn->serv;
    pSe->instance = pSn->inst;
    pSe->noOp1 = 0x00;
    pSe->majVer = pSn->majVer;
    pSe->minVer = pSn->minVer;

    sz += servAppRmNotifFillOption(pSn, cmd, pSe, pPos);

    return sz;
}

/*******************************************************************************
 *
 * servAppRmNotifFillSubEp - fill subscription endpoint in RM notification
 *
 * Fill in the RM notification with the IP endpoint option, depending on the
 * endpoint type.
 *
 * RETURNS: number of filled in bytes
 */

LOCAL uint32_t servAppRmNotifFillSubEp(SRVC_NODE* pSn, uint8_t* pPos, SUBS_CLNT* pSubInfo, SD_NUMBER_OPTION_1* pOpNo)
{
    OPTION* pOp;
    OP_IPV4_6* pIp;
    uint32_t sz = 0; /* filled bytes */
    ADDR_INFO* pAddrInfo;

    (void)pSn;
    pAddrInfo = &pSubInfo->addr;

    pOp = (OPTION*)pPos; /* use only length and type */
    pPos = pPos + SOMEIP_SD_OPTION_FORMAT_SIZE;
    sz = SOMEIP_SD_OPTION_FORMAT_SIZE;

    pIp = (OP_IPV4_6*)pPos;
    pPos = pPos + sizeof(OP_IPV4_6);
    sz += sizeof(OP_IPV4_6);

    if (AF_INET == pAddrInfo->family) {
        pOp->type = SD_OP_IP4_ENDPOINT;
        pOp->length = SOMEIP_SD_OP_IPv4_LEN;
        pIp->type = SD_OP_IP4_ENDPOINT;
        pIp->addr4_6.v4 = ((struct sockaddr_in*)&pAddrInfo->addr)->sin_addr;
    } else if (AF_INET6 == pAddrInfo->family) {
        pOp->type = SD_OP_IP6_ENDPOINT;
        pOp->length = SOMEIP_SD_OP_IPv6_LEN;
        pIp->type = SD_OP_IP6_ENDPOINT;
        pIp->addr4_6.v6 = ((struct sockaddr_in6*)&pAddrInfo->addr)->sin6_addr;
    }

    pIp->proto = pSubInfo->proto;
    pIp->port = pSubInfo->port;

    *pOpNo = *pOpNo + 1;

    return sz;
}

/*******************************************************************************
 *
 * servAppRmNotifFillEvGrEntry - fill event group entry in RM notification
 *
 * Fill RM notification buffer with the event group, depending on specified
 * command.
 *
 * RETURNS: N/A
 */

LOCAL uint32_t
servAppRmNotifFillEvGrEntry(SRVC_NODE* pSn, LCL_CMD cmd, uint8_t* pPos, EVGR_ENTRY* pEe, SUBS_CLNT* pSubInfo)
{
    EVGR_ENTRY* pEvGrEn;
    uint32_t sz = 0; /* filled bytes */

    pEvGrEn = (EVGR_ENTRY*)pPos;
    sz = sizeof(EVGR_ENTRY);
    pPos = pPos + sz;

    pEvGrEn->ttl = SOMEIP_SD_TTL_EXP;
    switch (cmd) {
    case LCL_CMD_SUB_EVGR:
        pEvGrEn->ttl = pSn->pSvc->cfg.sdTtl;
        pEvGrEn->type = SD_EN_SUB_EVGRP;
        break;
    case LCL_CMD_SUB_EVGR_STOP:
        pEvGrEn->type = SD_EN_SUB_EVGRP; /* TTL = 0 */
        break;
    case LCL_CMD_SUB_EVGR_ACK:
        pEvGrEn->ttl = pSn->pSvc->cfg.sdTtl;
        pEvGrEn->type = SD_EN_SUB_EVGRP_ACK;
        break;
    case LCL_CMD_SUB_EVGR_NACK:
        pEvGrEn->type = SD_EN_SUB_EVGRP_ACK; /* TTL = 0 */
        break;
    default:
        break;
    }
    pEvGrEn->service = pSn->serv;
    pEvGrEn->instance = pSn->inst;
    pEvGrEn->noOp1 = 0x00;
    pEvGrEn->majVer = pSn->majVer;
    pEvGrEn->evgr = pEe->evgr;

    sz += servAppRmNotifFillSubEp(pSn, pPos, pSubInfo, &pEvGrEn->noOp1);

    return sz;
}

/*******************************************************************************
 *
 * servAppRmNotifFillOptionIp - fill IP option in RM notification
 *
 * Fill in the RM notification with the IP endpoint option, depending on the
 * endpoint type.
 *
 * RETURNS: number of filled in bytes
 */

LOCAL uint32_t servAppRmNotifFillOptionIp(SRVC_NODE* pSn, uint8_t* pPos, SD_NUMBER_OPTION_1* pOpNo)
{
    OPTION* pOp;
    OP_IPV4_6* pIp;
    uint32_t sz = 0; /* filled bytes */
    ADDR_INFO* pAddrInfo;
    SD_OPTION_PROTO proto;
    ENDP_NODE* pEPN;

    pEPN = pSn->pEpn;
    pAddrInfo = &pEPN->lAddr;
    if (ENDP_UDP == pSn->pEpn->type) {
        proto = SD_L4PROTO_UDP;
    } else if (ENDP_TCP == pSn->pEpn->type) {
        proto = SD_L4PROTO_TCP;
    } else {
        proto = SD_L4PROTO_LOCAL;
    }

    pOp = (OPTION*)pPos; /* use only length and type */
    pPos = pPos + SOMEIP_SD_OPTION_FORMAT_SIZE;
    sz = SOMEIP_SD_OPTION_FORMAT_SIZE;

    pIp = (OP_IPV4_6*)pPos;
    pPos = pPos + sizeof(OP_IPV4_6);
    sz += sizeof(OP_IPV4_6);

    if (AF_INET == pAddrInfo->family) {
        pOp->type = SD_OP_IP4_ENDPOINT;
        pOp->length = SOMEIP_SD_OP_IPv4_LEN;
        pIp->type = SD_OP_IP4_ENDPOINT;
        pIp->addr4_6.v4 = ((struct sockaddr_in*)&pAddrInfo->addr)->sin_addr;
    } else if (AF_INET6 == pAddrInfo->family) {
        pOp->type = SD_OP_IP6_ENDPOINT;
        pOp->length = SOMEIP_SD_OP_IPv6_LEN;
        pIp->type = SD_OP_IP6_ENDPOINT;
        pIp->addr4_6.v6 = ((struct sockaddr_in6*)&pAddrInfo->addr)->sin6_addr;
    }
    pIp->proto = proto;

    pIp->port = pEPN->port;

    *pOpNo = *pOpNo + 1;

    return sz;
}

/*******************************************************************************
 *
 * servAppRmNotifFillOption - fill service option in RM notification
 *
 * Fill in the option for the offered service, IP and configuration (if needed).
 *
 * RETURNS: number of filled bytes in buffer
 */

LOCAL uint32_t servAppRmNotifFillOption(SRVC_NODE* pSn, LCL_CMD cmd, SERV_ENTRY* pSe, uint8_t* pPos)
{
    uint32_t sz; /* filled bytes */
    OPTION* pOp;
    OP_CONFIG* pCfg;
    BOOL bFillIp;

#if SOMEIP_USE_RM_COM
    bFillIp = FALSE;
#else
    bFillIp = TRUE;
#endif

    /* IPv4/IPv6 endpoint */

    sz = 0;
    if (cmd != LCL_CMD_OFFER) {
        return sz;
    }

    if (bFillIp) {
        sz = servAppRmNotifFillOptionIp(pSn, pPos, &pSe->noOp1);
        pPos += sz;
    }

    /* announcing non-SOME/IP protocol */

    if (SOMEIP_OTHER_SERV == pSe->service) {
        pOp = (OPTION*)pPos; /* use only length and type */
        pPos = pPos + SOMEIP_SD_OPTION_FORMAT_SIZE;
        sz += SOMEIP_SD_OPTION_FORMAT_SIZE;

        pCfg = (OP_CONFIG*)pPos;
        pPos = pPos + sizeof(OP_CONFIG);
        sz += sizeof(OP_CONFIG);

        pOp->type = SD_OP_CONFIGURATION;
        pOp->length = (SD_OPTION_LEN)(strlen(SOMEIP_SD_OTHERSERV_STR) + strlen(pSn->pSvc->cfg.pServices->pOtherServ));

        memset(pCfg->key, '\0', SD_CFGOP_KEY_LEN);
        memset(pCfg->value, '\0', SD_CFGOP_VALUE_LEN);
        memcpy(pCfg->key, SOMEIP_SD_OTHERSERV_STR, strlen(SOMEIP_SD_OTHERSERV_STR));
        memcpy(pCfg->value, pSn->pSvc->cfg.pServices->pOtherServ, strlen(pSn->pSvc->cfg.pServices->pOtherServ));
        pSe->noOp1++;
    }

    return sz;
}

/*******************************************************************************
 *
 * servAppNotifyRouterMan - notify RM
 *
 * Create notification and send it to RM, depending on the specified command
 * Based on the <cmd> parameter, it can be:
 * - OFFER
 *       - entry + opt (1|2)
 * - OFFER_STOP
 *       - entry
 * - FIND
 *       - entry
 * - FIND_STOP
 *       -entry
 * - PING
 *
 * RETURNS: STATUS
 * OK - notification successfully created and sent to RM
 * ERROR - could not alloc memory for notification buffer or could not send on
 * communication channel to RM
 */

LOCAL STATUS servAppNotifyRouterMan(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, LCL_CMD cmd, void* par1, void* par2)
{
    uint8_t pBuf[SOMEIP_MAX_LOC_CMD_SIZE];
    uint8_t* pPos;
    STATUS rc;
    uint32_t sz; /* actual message size to be sent */
    SOMEIP_HEADER* pHdr;

    memset(pBuf, '\0', SOMEIP_MAX_LOC_CMD_SIZE);

    pPos = pBuf;

    pHdr = (SOMEIP_HEADER*)pPos;
    sz = sizeof(SOMEIP_HEADER);
    pPos = pBuf + sz;
    servAppRmNotifFillHeader(pSa, pHdr);

    switch (cmd) {
    case (LCL_CMD_OFFER):
    case (LCL_CMD_OFFER_STOP):
    case (LCL_CMD_FIND):
    case (LCL_CMD_FIND_STOP):
        sz += servAppRmNotifFillServEntry(pSn, cmd, pPos);
        pPos = pBuf + sz;

        if (isDbg(SOMEIP_DBG_LOCAL_COM_BUF)) {
            const char* bufType[4] = {"offer", "stop offer", "find", "stop find"};
            someipBufferPrint(bufType[cmd - LCL_CMD_OFFER], pBuf, sz, PRINT_MODE_HEX);
        }
        break;

    case (LCL_CMD_SUB_EVGR):
    case (LCL_CMD_SUB_EVGR_STOP): {
        EVGR_ENTRY* pEe;
        SUBS_CLNT* pSubInfo;

        pEe = (EVGR_ENTRY*)par1;
        pSubInfo = (SUBS_CLNT*)par2;
        sz += servAppRmNotifFillEvGrEntry(pSn, cmd, pPos, pEe, pSubInfo);
        pPos = pBuf + sz;

        if (isDbg(SOMEIP_DBG_LOCAL_COM_BUF)) {
            const char* bufType[2] = {"subscribe", "subscribe stop"};
            someipBufferPrint(bufType[cmd - LCL_CMD_SUB_EVGR], pBuf, sz, PRINT_MODE_HEX);
        }
    } break;
    case (LCL_CMD_SUB_EVGR_ACK):
    case (LCL_CMD_SUB_EVGR_NACK): {
        EVGR_ENTRY* pEe;
        SUBS_CLNT* pSubInfo;

        pEe = (EVGR_ENTRY*)par1;
        pSubInfo = (SUBS_CLNT*)par2;
        sz += servAppRmNotifFillEvGrEntry(pSn, cmd, pPos, pEe, pSubInfo);
        pPos = pBuf + sz;

        if (isDbg(SOMEIP_DBG_LOCAL_COM_BUF)) {
            const char* bufType[2] = {"subscribe ack", "subscribe nack"};
            someipBufferPrint(bufType[cmd - LCL_CMD_SUB_EVGR_ACK], pBuf, sz, PRINT_MODE_HEX);
        }
    } break;
#ifdef SOMEIP_REM_SVC_MON
    case (LCL_CMD_PING):
        pHdr->method = SOMEIP_SD_PING;
        *pPos = pSa->pingCount;
        sz++;
        break;
#endif
#if SOMEIP_USE_RM_COM
    case (LCL_CMD_OFFER_EV):
    case (LCL_CMD_STOP_OFFER_EV):
    case (LCL_CMD_REQUEST_EV):
    case (LCL_CMD_RELEASE_EV):
    case (LCL_CMD_SUBSCRIBE_EV):
    case (LCL_CMD_UNSUBSCRIBE_EV):
    case (LCL_CMD_SET_EVENT): {
        LCL_EV_HND* pEvHnd;
        SOMEIP_MESSAGE* pMsg;

        pHdr->method = SOMEIP_SD_EV_HND;
        pEvHnd = (LCL_EV_HND*)par1;
        pMsg = (SOMEIP_MESSAGE*)par2;
        sz += servAppRmNotifFillEvHnd(cmd, pPos, pEvHnd, pMsg);
        pPos = pBuf + sz;

        if (isDbg(SOMEIP_DBG_LOCAL_COM_BUF)) {
            char* bufType[6] = {"offer event",
                "stop offer event",
                "request event",
                "release event",
                "subscribe event",
                "unsubscribe event"};
            someipBufferPrint(bufType[cmd - LCL_CMD_OFFER_EV], pBuf, sz, PRINT_MODE_HEX);
        }
    } break;
#endif
    default:
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Unknown local command [%d]", cmd);
        break;
    }

#ifdef SOMEIP_USE_LCL_SRV_EP_TO_RESP
    pSa->pLclSrvEndp->destId = SOMEIP_ROUTER_LOCAL_SOCKET_ID;
    rc = localServerEndpointSend(pSa->pLclSrvEndp, pBuf, sz);
#else
    rc = localClientEndpointSend(pSa->pLclClntRMEndp, pBuf, sz);
#endif
    return rc;
}

/*******************************************************************************
 *
 * servAppMsgProcSdSrvEn - process service discovery service entry message
 *
 * This is routine is used to process service entry message.
 *
 * RETURNS: STATUS
 * - OK - processing successfully done
 * - ERROR - can not get endpoint address details
 */

LOCAL STATUS servAppMsgProcSdSrvEn(SERVICE_APPLICATION* pSa, uint8_t* pData, uint32_t len)
{
    SOMEIP_HEADER* pMsgHeader;
    SERV_ENTRY* pSe;
    OP_IPV4_6* pIpOp;
    OPTION* pOption;
    ADDR_INFO addr;
    ENDP_TYPE epType = ENDP_LOCAL;
    STATUS rc = OK;

    (void)len;
    pMsgHeader = (SOMEIP_HEADER*)pData;
    pSe = (SERV_ENTRY*)(pData + sizeof(SOMEIP_HEADER));

    if (pSe->noOp1 != 0) {
        pOption = (OPTION*)(pData + sizeof(SOMEIP_HEADER) + sizeof(SERV_ENTRY));
        (void)pOption;

        pIpOp = (OP_IPV4_6*)(pData + sizeof(SOMEIP_HEADER) + sizeof(SERV_ENTRY) + SOMEIP_SD_OPTION_FORMAT_SIZE);

        rc = svcSdGetEpAddr(pSa->pSvc, pIpOp, &addr, &epType);
        if (rc != OK) {
            return rc;
        }
    }

    servAppSdSeMsgProc(pSa, pSe, &addr, pMsgHeader->client, (SD_TYPE)epType);
    return rc;
}

/*******************************************************************************
 *
 * servAppMsgProcSdEvGrEn - process service discovery event group message
 *
 * This is routine is used to process event group message.
 *
 * RETURNS: STATUS:
 * - OK - processing successfully done
 * - ERROR - can not get endpoint address details
 */

LOCAL STATUS servAppMsgProcSdEvGrEn(SERVICE_APPLICATION* pSa, uint8_t* pData, uint32_t len)
{
    SOMEIP_HEADER* pMsgHeader;
    EVGR_ENTRY* pEe;
    OP_IPV4_6* pIpOp;
    OPTION* pOption;
    ADDR_INFO addr;
    ADDR_INFO* pAddr;
    ENDP_TYPE epType;
    STATUS rc;

    (void)len;

    pMsgHeader = (SOMEIP_HEADER*)pData;
    pEe = (EVGR_ENTRY*)(pData + sizeof(SOMEIP_HEADER));

    if (SD_EN_SUB_EVGRP == pEe->type) {
        pOption = (OPTION*)(pData + sizeof(SOMEIP_HEADER) + sizeof(EVGR_ENTRY));
        (void)pOption;
        pIpOp = (OP_IPV4_6*)(pData + sizeof(SOMEIP_HEADER) + sizeof(EVGR_ENTRY) + SOMEIP_SD_OPTION_FORMAT_SIZE);

        rc = svcSdGetEpAddr(pSa->pSvc, pIpOp, &addr, &epType);
        if (rc != OK) {
            return rc;
        }
        pAddr = &addr;
    } else {
        pAddr = NULL;
        epType = 0;
    }

    servAppSdEvgrMsgProc(pSa, pEe, pAddr, pMsgHeader->client, epType);

    return OK;
}

/*******************************************************************************
 *
 * servAppMsgProcSd - process service discovery message
 *
 * This is routine is used to process the service discovery message.
 *
 * RETURNS: N/A
 */

LOCAL void servAppMsgProcSd(SERVICE_APPLICATION* pSa, uint8_t* pData, uint32_t len)
{
    SD_TYPE sdType;

    sdType = *((SD_TYPE*)(pData + sizeof(SOMEIP_HEADER)));

    if ((sdType == SD_EN_FIND_SERV) || (sdType == SD_EN_OFFER_SERV)) {
        servAppMsgProcSdSrvEn(pSa, pData, len);
    } else if ((sdType == SD_EN_SUB_EVGRP) || (sdType == SD_EN_SUB_EVGRP_ACK)) {
        servAppMsgProcSdEvGrEn(pSa, pData, len);
    }
}

/*******************************************************************************
 *
 * servAppHndCbkAvail - handle availability callbacks
 *
 * Loop through the registered available callbacks list and consider the ones
 * matching with available service (service, instance).ANY value is also
 * considered for both service and instance.
 *
 * RETURNS: N/A
 */

LOCAL void servAppHndCbkAvail(SRVC_NODE* pSn, SERV_ENTRY* pSe, BOOL isAvail)
{
    SERVICE_APPLICATION* pSa;
    SA_AVL_CBK_NODE* pCbkNode = NULL;

    pSa = (SERVICE_APPLICATION*)pSn->pSvc->pParent;

    SLIST_FOREACH(pCbkNode, &pSa->cbkListAvail, node)
    {
        if ((SOMEIP_ANY_SERVICE == pCbkNode->info.serv)
            || ((pSe->service == pCbkNode->info.serv)
                && ((SOMEIP_ANY_INSTANCE == pCbkNode->info.inst) || (pSe->instance == pCbkNode->info.inst)))) {
            pCbkNode->info.pCbk(pSa, pSe->service, pSe->instance, isAvail);
        }
    }
}

/*******************************************************************************
 *
 * servAppHndCbkMsg - handle on message callbacks
 *
 * Loop through registered message callbacks list and considered the ones
 * matching with the received message (service, instance, method). ANY value is
 * also considered for all service, instance and method.
 *
 * RETURNS: N/A
 * /// @uptrace{SWS_CM_11276, 6c345ae4307eb7666b04f93239316e4a7d4b0107}
 */

LOCAL void servAppHndCbkMsg(SRVC_NODE* pSn, SOMEIP_MESSAGE* pMsg)
{
    SERVICE_APPLICATION* pSa;
    SA_MSG_CBK_NODE* pCbkNode = NULL;
    SOMEIP_HEADER* pHdr;

    pSa = (SERVICE_APPLICATION*)pSn->pSvc->pParent;
    pHdr = pMsg->pHdr;
    uint8_t* pCheckedData;
    uint8_t* pBuf;

    SOMEIP_DBG(SOMEIP_DBG_RX,
        "SOME/IP-SA received message [%d] on Service [0x%04X:0x%04X:"
        "0x%04X] client [0x%04X] len [%d]",
        pMsg->pHdr->msgType,
        pMsg->pHdr->service,
        pMsg->pHdr->instance,
        pMsg->pHdr->method,
        pMsg->pHdr->client,
        pMsg->pPld->size);

    SLIST_FOREACH(pCbkNode, &pSa->cbkListMsg, node)
    {
        if (((SOMEIP_ANY_SERVICE == pCbkNode->info.serv) || (pHdr->service == pCbkNode->info.serv))
            && ((SOMEIP_ANY_INSTANCE == pCbkNode->info.inst) || (pHdr->instance == pCbkNode->info.inst))
            && ((SOMEIP_ANY_METHOD == pCbkNode->info.meth) || (pHdr->method == pCbkNode->info.meth))) {

            SOMEIP_LOG(SOMEIP_LOG_INFO, "ServApp | servAppHndCbkMsg - Check if secoc verification is needed");
            bool bIsSecured = secoc_is_msg_secured(pHdr->service, pHdr->method, pSn->pEpn->port);
            if (bIsSecured) {
                uint32_t authBufSize = pMsg->pPld->size - secoc_wrapper_getHeaderSize(pHdr->service, pHdr->method);
                uint8_t* pAuthBuf = malloc(authBufSize);

                bool bVerifyResult = secoc_wrapper_verify(
                    pHdr->service, pHdr->method, pMsg->pPld->pData, pMsg->pPld->size, pAuthBuf, &authBufSize);
                if (bVerifyResult) {
                    /* secured pdu verification was successful and we have valid values for authentic pdu*/
                    pMsg->pPld->pData = pAuthBuf;
                    pMsg->pPld->size = authBufSize;
                } else {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC| Error in pdu security verification, message discarded");
                    return NULL;
                }
            }

            if (pSa->pSvc->cfg._config.e2eEnabled) {
                pBuf = malloc(sizeof(SOMEIP_HEADER) + pMsg->pPld->size);
                (void)memcpy(pBuf, pMsg->pHdr, sizeof(SOMEIP_HEADER));
                if (pMsg->pPld->size > 0) {
                    (void)memcpy(pBuf + sizeof(SOMEIP_HEADER), pMsg->pPld->pData, pMsg->pPld->size);
                }
                pCheckedData = (uint8_t*)malloc(pMsg->pPld->size - pSa->pSvc->cfg._config.e2eHeader);
                STATUS bMsgStatus = e2e_wrapper_check(pBuf,
                    (pMsg->pPld->size + sizeof(SOMEIP_HEADER)),
                    pSa->pSvc->cfg._config,
                    pCheckedData,
                    sizeof(SOMEIP_HEADER));
                free(pBuf);
                SOMEIP_LOG(SOMEIP_LOG_INFO, "E2E Check bMsgStatus: %d", bMsgStatus);
                if (bMsgStatus == 0) {
                    SOMEIP_LOG(SOMEIP_LOG_INFO, "servAppHndCbkMsg: Info E2E CHECK PASSED");
                    pMsg->pPld->pData = pCheckedData;
                    pMsg->pPld->size -= pSa->pSvc->cfg._config.e2eHeader;
                    SOMEIP_LOG(SOMEIP_LOG_INFO, "servAppHndCbkMsg: Payload size: %d", pMsg->pPld->size);
                } else {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR, "servAppHndCbkMsg: Error E2E CHECK FAILED");
                    return NULL;
                }
            }
            pCbkNode->info.pCbk(pSa, pMsg);
        }
    }
}

/*******************************************************************************
 *
 * servAppHndCbkSub - handle on subscription callbacks
 *
 * Loop through registered subscription callbacks list and considered the ones
 * matching with the specified info (service, instance, event group).
 *
 * RETURNS: N/A
 */

LOCAL void servAppHndCbkSub(SRVC_NODE* pSn, SERVICE serv, INSTANCE inst, EVGR evgr, SUBS_STATE subSt)
{
    SERVICE_APPLICATION* pSrvApp;
    SA_SUB_CBK_NODE* pCbkNode = NULL;

    pSrvApp = (SERVICE_APPLICATION*)pSn->pSvc->pParent;

    SLIST_FOREACH(pCbkNode, &pSrvApp->cbkListSub, node)
    {
        if ((serv == pCbkNode->info.serv) && (inst == pCbkNode->info.inst)
            && ((evgr == pCbkNode->info.evgr) || (SOMEIP_ANY_METHOD == pCbkNode->info.evgr))) {
            pCbkNode->info.pCbk(pSrvApp, serv, inst, evgr, subSt);
        }
    }
}

#if !SOMEIP_USE_RM_COM /* com via RouterManager */

/*******************************************************************************
 *
 * servAppServEpSend - send on server enpoint
 *
 * This routine is used to send a message on a server endpoint.
 *
 * RETURNS: STATUS
 * ERROR - cannot alloc message buffer, unknown endpoint type or could not send
 * on endpoint
 * OK - operation succeeded
 */

LOCAL STATUS servAppServEpSend(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn)
{
    uint8_t* pBuf;
    STATUS rc;
    SOMEIP_PAYLOAD* pPld;
    UDP_SRV_EPOINT* pUdpSEp;

    pPld = pMsg->pPld;

    if (pMsg->isLoc) {
        pMsg->pHdr->length = SOMEIP_HEADER_DEF_LENGTH + (LENGTH)pPld->size;
        pBuf = malloc(sizeof(SOMEIP_HEADER) + pPld->size);

        if (NULL == pBuf) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc send buffer");
            return ERROR;
        }

        (void)memcpy(pBuf, pMsg->pHdr, sizeof(SOMEIP_HEADER));

        if (pPld->size > 0) {
            (void)memcpy(pBuf + sizeof(SOMEIP_HEADER), pPld->pData, pPld->size);
        }
        pSa->pLclSrvEndp->destId = pMsg->pHdr->client;
        rc = localServerEndpointSend(pSa->pLclSrvEndp, (void*)pBuf, sizeof(SOMEIP_HEADER) + (int)pPld->size);
        free(pBuf);
    } else {
        REM_CLNT remClnt;

        if (OK != svcRemClntGet(pSn, pMsg->pHdr->client, &remClnt)) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Remote client not found");
            return ERROR;
        }

        if ((pPld->size > SOMEIP_HEADER_PAYLOAD_SIZE) && !pMsg->reliable) {
            if (SOMEIP_TP_EN) /* TP and UDP */
            {
                return svcTpTxStart(pSa->pSvc, pSn, pMsg);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Current payload max size set to: %d", SOMEIP_HEADER_PAYLOAD_SIZE);
                return ERROR;
            }
        }

        /* serialize message */

        pMsg->pHdr->length += pPld->size;
        (void)someipMessageHeaderSerial(pMsg);
        pMsg->pSer->pSerStr(pMsg->pSer, (uint8_t*)pPld->pData, (uint32_t)pPld->size);

        if (ENDP_UDP == pSn->pEpn->type) {
            pUdpSEp = (UDP_SRV_EPOINT*)pSn->pEpn->pEP;
            pUdpSEp->pToAddr = &remClnt.addr;
            pUdpSEp->toPort = remClnt.port;
            rc = udpServerEndpointSend(pUdpSEp, (void*)pMsg->pSer->pData, (int)pMsg->pSer->pos);
        } else if (ENDP_TCP == pSn->pEpn->type) {
            rc = tcpServerEndpointSend(remClnt.pRmtEpN, (void*)pMsg->pSer->pData, (int)pMsg->pSer->pos);
            if (rc != OK) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "TCP connection lost");
                return E_TIMEOUT;
            }
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Unknown enpdoint type");
            return ERROR;
        }
    }

    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not send.");
    }
    return rc;
}

/*******************************************************************************
 *
 * servAppClntEpSend - send on client endpoint
 *
 * This routine is used to send a message on a client endpoint.
 *
 * RETURNS: STATUS
 * ERROR - cannot alloc message buffer, unknown endpoint type, or can not send on
 * endpoint
 * OK - operation succeeded
 */

LOCAL STATUS servAppClntEpSend(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn)
{
    uint8_t* pBuf;
    STATUS rc;
    SOMEIP_PAYLOAD* pPld;
    LCL_CLNT_EPOINT* pLclCEp;

    pPld = pMsg->pPld;

    if (ENDP_LOCAL == pSn->pEpn->type) {
        pLclCEp = (LCL_CLNT_EPOINT*)pSn->pEpn->pEP;
        pMsg->pHdr->client = pSa->pSvc->clntId;

        pBuf = malloc(sizeof(SOMEIP_HEADER) + pPld->size);
        if (NULL == pBuf) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Mem alloc ERROR !");
            return ERROR;
        }

        (void)memcpy(pBuf, pMsg->pHdr, sizeof(SOMEIP_HEADER));

        if (pPld->size > 0) {
            (void)memcpy(pBuf + sizeof(SOMEIP_HEADER), pPld->pData, pPld->size);
        }

        rc = localClientEndpointSend(pLclCEp, pBuf, (uint32_t)(sizeof(SOMEIP_HEADER) + pPld->size));
        free(pBuf);
    } else {
        if ((pPld->size > SOMEIP_HEADER_PAYLOAD_SIZE) && !pMsg->reliable) {
            if (SOMEIP_TP_EN) /* TP and UDP */
            {
                return svcTpTxStart(pSa->pSvc, pSn, pMsg);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Current payload max size set to: %d", SOMEIP_HEADER_PAYLOAD_SIZE);
                return ERROR;
            }
        }

        /* serialize message */

        pMsg->pHdr->length += pPld->size;
        someipMessageHeaderSerial(pMsg);
        pMsg->pSer->pSerStr(pMsg->pSer, pPld->pData, pPld->size);

        if (ENDP_UDP == pSn->pEpn->type) {
            rc = udpClientEndpointSend((UDP_CLNT_EPOINT*)pSn->pEpn->pEP, pMsg->pSer->pData, pMsg->pSer->pos);
        } else if (ENDP_TCP == pSn->pEpn->type) {
            rc = tcpClientEndpointSend((TCP_CLNT_EPOINT*)pSn->pEpn->pEP, pMsg->pSer->pData, pMsg->pSer->pos);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Unknown enpdoint type");
            return ERROR;
        }
    }
    return rc;
}

#endif /* SOMEIP_USE_RM_COM */

/*******************************************************************************
 *
 * servAppOfferEvent - offer event to other communicating partners
 *
 * This routine is used to enable event handling in the specified event group.
 *
 * RETURNS: STATUS
 * - ERROR - service not offered, cannot create event node, cannot create event
 * group node, cannot register event to event group
 * - OK - operation succeeded
 */

STATUS servAppOfferEvent(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr, BOOL isField)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] offer event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not offered");
        return ERROR;
    }

    /* check if event is already offered */

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        pEvN = svcCreateEvNode(pSn, ev, isField);
        if (NULL == pEvN) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offer event [%d]", ev);
            return ERROR;
        }
    }

    pEvGrN = svcFindEvGrInSn(pSn, evgr);
    if (NULL == pEvGrN) {
        pEvGrN = svcCreateEvgrNode(pSn, evgr);
        if (NULL == pEvGrN) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offer event group [%d]", evgr);
            return ERROR;
        }
        pEvGrN->pInfo->state = SUBS_STATE_OFFERED;
    }

    rc = svcRegisterEv(pSn, pEvN, pEvGrN);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not register event [%d] in group [%d]", ev, evgr);
        return ERROR;
    }

#if SOMEIP_USE_RM_COM
    {
        LCL_EV_HND evHnd;

        evHnd.serv = serv;
        evHnd.inst = inst;
        evHnd.ev = ev;
        evHnd.evgr = evgr;
        evHnd.isField = isField;

        rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_OFFER_EV, &evHnd, NULL);
        if (ERROR == rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM OFFER EVENT");
            return ERROR;
        }
    }
#endif

    return OK;
}

/*******************************************************************************
 *
 * servAppStopOfferEvent - stop offer event to other communicating partners
 *
 * This routine is used to disable event handling in the specified event group.
 *
 * RETURNS: STATUS
 * - ERROR - service not offered, event or event group not offered, cannot
 * unregister event/event group
 * - OK - operation succeeded
 */

STATUS servAppStopOfferEvent(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] stop offer event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not offered");
        return ERROR;
    }

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event not offered [%d]", ev);
        return ERROR;
    }

    pEvGrN = svcFindEvGrInSn(pSn, evgr);
    if (NULL == pEvGrN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event group not offered [%d]", evgr);
        return ERROR;
    }

    rc = svcUnregisterEv(pSn, pEvN, pEvGrN);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not unregister event [%d] in group [%d]", ev, evgr);
        return ERROR;
    }

#if SOMEIP_USE_RM_COM
    {
        LCL_EV_HND evHnd;

        evHnd.serv = serv;
        evHnd.inst = inst;
        evHnd.ev = ev;
        evHnd.evgr = evgr;

        rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_STOP_OFFER_EV, &evHnd, NULL);
        if (ERROR == rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM STOP OFFER EVENT");
            return ERROR;
        }
    }
#endif

    return OK;
}

/*******************************************************************************
 *
 * servAppRequestEvent - request event in event group
 *
 * This routine is used to request an event from the specified event group
 *
 * RETURNS: STATUS
 * - ERROR - service not requested, cannot create event/event group,
 * cannot register event to event group
 * - OK - operation succeeded
 */

STATUS servAppRequestEvent(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr, BOOL isField)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] request event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not requested");
        return ERROR;
    }

    /* check if event is already requested */

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        pEvN = svcCreateEvNode(pSn, ev, isField);
        if (NULL == pEvN) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offer event [%d]", ev);
            return ERROR;
        }
    }

    pEvGrN = svcFindEvGrInSn(pSn, evgr);
    if (NULL == pEvGrN) {
        pEvGrN = svcCreateEvgrNode(pSn, evgr);
        if (NULL == pEvGrN) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offer event group [%d]", evgr);
            return ERROR;
        }
    }

    rc = svcRegisterEv(pSn, pEvN, pEvGrN);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not register event [%d] in group [%d]", ev, evgr);
        return ERROR;
    }

#if SOMEIP_USE_RM_COM
    {
        LCL_EV_HND evHnd;

        evHnd.serv = serv;
        evHnd.inst = inst;
        evHnd.ev = ev;
        evHnd.evgr = evgr;
        evHnd.isField = isField;

        rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_REQUEST_EV, &evHnd, NULL);
        if (ERROR == rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM REQUEST EVENT");
            return ERROR;
        }
    }
#endif

    return OK;
}

/*******************************************************************************
 *
 * servAppReleaseEvent - release event in event group
 *
 * This routine is used to release to an event from the specified event group
 *
 * RETURNS: STATUS
 * - ERROR - cannot release the event
 * - OK - operation succeeded
 */

STATUS servAppReleaseEvent(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr)
{
    SRVC_NODE* pSn;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] release event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not requested");
        return ERROR;
    }

#if SOMEIP_USE_RM_COM
    {
        STATUS rc;
        LCL_EV_HND evHnd;

        evHnd.serv = serv;
        evHnd.inst = inst;
        evHnd.ev = ev;
        evHnd.evgr = evgr;

        rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_REQUEST_EV, &evHnd, NULL);
        if (ERROR == rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM REQUEST EVENT");
            return ERROR;
        }
    }
#else
    (void)ev;
    (void)evgr;
#endif

    return OK;
}

/*******************************************************************************
 *
 * servAppSubscribe - subscribe to event group
 *
 * This routine is used to subscribe an event to the specified event group
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 */

STATUS servAppSubscribe(SERVICE_APPLICATION* pSa,
    SERVICE serv,
    INSTANCE inst,
    EVGR evgr,
    MAJOR_VERSION majVer,
    EVENT ev)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    (void)majVer;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] subscribe event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not requested [0x%04X:0x%04X]", serv, inst);
        return ERROR;
    }

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event not requested [%d]", ev);
        return ERROR;
    }

    pEvGrN = svcFindEvGrInSn(pSn, evgr);
    if (NULL == pEvGrN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event group not requested [%d]", evgr);
        return ERROR;
    }

    /* subscribe only when service is available - client endpoint created */

    rc = OK;
    if (pSn->avail) {
        rc = servAppSendGroupEvent(pSn, pEvGrN, LCL_CMD_SUB_EVGR);
        if (rc == OK) {
            pEvGrN->pInfo->state = SUBS_STATE_IN_PROG;
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * servAppUnsubscribe - unsubscribe an event from event group
 *
 * This routine is used to unsubscribe an event from the specified event group.
 *
 * RETURNS: STATUS
 * - ERROR - cannot unsubscribe
 * - OK - operation succeeded
 */

STATUS servAppUnsubscribe(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVGR evgr)
{
    SOMEIP_LOG(SOMEIP_LOG_INFO,
        "SOME/IP-SA [0x%04X] unsubscribe event "
        "[0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        evgr,
        serv,
        inst);

    SRVC_NODE* pSn = svcFindService(pSa->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not requested [0x%04X:0x%04X]", serv, inst);
        return ERROR;
    }

    EVGR_NODE* pEvGrN = svcFindEvGrInSn(pSn, evgr);
    if (NULL == pEvGrN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event group not requested [0x%04X:0x%04X:0x%04X]", evgr, serv, inst);
        return ERROR;
    }

    /* unsubscribe only when service is available - client endpoint created */

    STATUS rc = OK;
    if (pSn->avail) {
        rc = servAppSendGroupEvent(pSn, pEvGrN, LCL_CMD_SUB_EVGR_STOP);
        if (rc != OK) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Error on unsubscribe event group [0x%04X:0x%04X:0x%04X]", evgr, serv, inst);
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * servAppReqServ - request service instances
 *
 * This routine is used for requesting a service instances.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create find service message
 * - OK - operation succeeded
 */

STATUS servAppRequestServ(SERVICE_APPLICATION* pSa,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer)
{
    STATUS rc;
    SRVC_NODE* pSn;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-SA [0x%04X] request service "
        "[0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_ANY);
    if (NULL != pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service already present!");
        return ERROR;
    }

    pSn = svcServNodeCreate(pSa->pSvc, serv, inst, majVer, minVer);
    if (NULL == pSn) {
        return ERROR;
    }
    pSn->srvType = SRV_FIND;

    rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_FIND, NULL, NULL);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM FIND");

        svcServNodeRemove(pSn);
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * servAppRelServ - release service instances
 *
 * This routine is used for releasing service previously requested.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create find service message
 * - OK - operation succeeded
 */

STATUS servAppReleaseServ(SERVICE_APPLICATION* pSa,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer)
{
    STATUS rc;
    SRVC_NODE* pSrvNode;

    (void)majVer;
    (void)minVer;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-SA [0x%04X] release service "
        "[0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        serv,
        inst);

    pSrvNode = svcFindService(pSa->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSrvNode) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not present");
        return ERROR;
    }

    rc = servAppNotifyRouterMan(pSa, pSrvNode, LCL_CMD_FIND_STOP, NULL, NULL);
    if (ERROR == rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM STOP FIND");
        return ERROR;
    }

    svcServNodeRemove(pSrvNode);

    return rc;
}

#if SOMEIP_USE_RM_COM
/* event is sent to subscribers from RouterManager */
#else

/*******************************************************************************
 *
 * servAppEvSendToSub - send event to subscriber
 *
 * This routine is used to send notification message on the specified subscriber.
 *
 * RETURNS: STATUS
 * - ERROR - cannot send message
 * - OK - operation succeeded
 */

LOCAL STATUS
servAppEvSendToSub(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, EV_NODE* pEvn, EVGR_NODE* pEgn, SUBS_NODE* pSbn)
{
    STATUS rc;
    SOMEIP_MESSAGE* pMsg;

    (void)pEgn;
    pMsg = pEvn->pInfo->pMsgNet;

    /* local subscriber */

    if (SOMEIP_CLIENT_INVALID != pSbn->info.clntInfo.clnt) {
        pSa->pLclSrvEndp->destId = pSbn->info.clntInfo.clnt;
        rc = localServerEndpointSend(
            pSa->pLclSrvEndp, pEvn->pInfo->pMsgLoc->pSer->pData, pEvn->pInfo->pMsgLoc->pSer->pos);
    } else if (SD_L4PROTO_UDP == pSbn->info.clntInfo.proto) {
        UDP_SRV_EPOINT* pUdpEp;

        pUdpEp = (UDP_SRV_EPOINT*)pSn->pEpn->pEP;
        pUdpEp->pToAddr = &pSbn->info.clntInfo.addr;
        rc = udpServerEndpointSend(pUdpEp, pMsg->pSer->pData, pMsg->pSer->pos);
    } else if (SD_L4PROTO_TCP == pSbn->info.clntInfo.proto) {
        /* find remote endpoint and send */

        TCP_RMT_EP_NODE* pRmtEpN;
        TCP_SRV_EPOINT* pTcpEp;

        pTcpEp = (TCP_SRV_EPOINT*)pSn->pEpn->pEP;

        pRmtEpN = tcpServerGetRmtEpByAddr(pTcpEp, &pSbn->info.clntInfo.addr);
        if (NULL != pRmtEpN) {
            rc = tcpServerEndpointSend(pRmtEpN, pMsg->pSer->pData, pMsg->pSer->pos);
        } else {
            rc = ERROR;
        }
    } else {
        rc = ERROR;
    }
    return rc;
}

/*******************************************************************************
 *
 * servAppEvSend - send event
 *
 * This routine is used to send notification message on the event group
 * containing the event.
 * Loop through all event groups on the service. In case event is part of the
 * event group, then send the notification to all subscribed clients.
 *
 * RETURNS: STATUS
 * - ERROR - cannot send message
 * - OK - operation succeeded
 */

LOCAL STATUS servAppEvSend(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, EV_NODE* pEvn)
{
    EVGR_NODE* pEgn = NULL;
    SUBS_NODE* pSbn = NULL;

    SLIST_FOREACH(pEgn, &pSn->evGrList, node)
    {
        if (NULL == svcFindEvInEvgrN(pEgn, pEvn->pInfo->id)) {
            continue;
        }

        SLIST_FOREACH(pSbn, &pEgn->pInfo->subsList, node)
        {
            servAppEvSendToSub(pSa, pSn, pEvn, pEgn, pSbn);
        }
    }
    return OK;
}
#endif /* SOMEIP_USE_RM_COM */

/*******************************************************************************
 *
 * servAppEvSet - setup the event
 *
 * This routine is used to setup the specified event with the specified payload.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 */

LOCAL STATUS servAppEvSet(SERVICE_APPLICATION* pSa, SRVC_NODE* pSn, EV_NODE* pEvn, SOMEIP_PAYLOAD* pPld)
{
    STATUS rc;
    /* local variable for code readability */
    SOMEIP_MESSAGE* pMsgLoc;
    SOMEIP_MESSAGE* pMsgNet;
    pMsgNet = pEvn->pInfo->pMsgNet;
    pMsgLoc = pEvn->pInfo->pMsgLoc;

    /* processing network message */
    /* update the payload, adjust the message length */
    pMsgNet->pPld = pPld;
    pMsgNet->pHdr->length = SOMEIP_HEADER_SIZE + pPld->size;

    /* serialize network message */
    pMsgNet->pSer->pReset(pMsgNet->pSer);
    (void)someipMessageHeaderSerial(pMsgNet); /* serialize header */
    (void)pMsgNet->pSer->pSerStr(
        pMsgNet->pSer, (uint8_t*)pMsgNet->pPld->pData, (uint32_t)pMsgNet->pPld->size); /* save in someipSerial struct */

    /* processing local message */
    /* update the payload, adjust the message length */
    pMsgLoc->pPld = pPld;
    pMsgLoc->pHdr->length = SOMEIP_HEADER_DEF_LENGTH + (LENGTH)pPld->size;

    /* copy header and data into someipMessage */
    (void)memcpy(pMsgLoc->pData, pMsgLoc->pHdr, sizeof(SOMEIP_HEADER));
    if (pPld->size > 0) {
        (void)memcpy(pMsgLoc->pData + sizeof(SOMEIP_HEADER), pPld->pData, pPld->size);
    }
    pMsgLoc->pSer->pos = sizeof(SOMEIP_HEADER) + pPld->size;

    /* TODO diovan send once or start cyclic */

#if SOMEIP_USE_RM_COM
    /* event is sent to all subscribers by RouterManager */

    {
        LCL_EV_HND evHnd;

        evHnd.serv = pSn->serv;
        evHnd.inst = pSn->inst;
        evHnd.ev = pEvn->pInfo->id;
        evHnd.isField = pEvn->pInfo->isFld;

        rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_SET_EVENT, &evHnd, pMsgLoc);
        if (ERROR == rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM SET EVENT");
            return ERROR;
        }
    }
#else
    rc = servAppEvSend(pSa, pSn, pEvn);
#endif

    /* the event node is reused. Clear payload after sending. */
    pEvn->pInfo->pMsgNet->pPld = NULL;
    pEvn->pInfo->pMsgLoc->pPld = NULL;
    return rc;
}

/*******************************************************************************
 *
 * servAppNotify - notify event
 *
 * This routine is used to send a notification on the specified event with a
 * specific payload
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 * /// @uptrace{SWS_CM_11274, 112ae89542b4d2772cbcd590d9accc14be31b613}
 */

STATUS servAppNotify(SERVICE_APPLICATION* pSa, SERVICE serv, INSTANCE inst, EVENT ev, SOMEIP_PAYLOAD* pPld)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EV_NODE* pEvN;
    uint8_t* pProtectedData = NULL;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] notify "
        "[0x%04X:0x%04X:0x%04X]",
        pSa->pSvc->clntId,
        ev,
        serv,
        inst);

    pSn = svcFindService(pSa->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not offered [0x%04X:0x%04X]", serv, inst);
        return ERROR;
    }

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event not offered [0x%04X]", ev);
        return ERROR;
    }
    if (pSa->pSvc->cfg._config.e2eEnabled) {
        uint8_t* pBuf;
        pEvN->pInfo->pMsgLoc->pHdr->length
            = SOMEIP_HEADER_DEF_LENGTH + (LENGTH)pPld->size + pSa->pSvc->cfg._config.e2eHeader;
        pProtectedData = (uint8_t*)malloc(pSa->pSvc->cfg._config.e2eHeader + pPld->size);
        pBuf = malloc(sizeof(SOMEIP_HEADER) + pPld->size);
        (void)memcpy(pBuf, pEvN->pInfo->pMsgLoc->pHdr, sizeof(SOMEIP_HEADER));
        if (pPld->size > 0) {
            (void)memcpy(pBuf + sizeof(SOMEIP_HEADER), pPld->pData, pPld->size);
        }
        e2e_wrapper_protect(pBuf,
            (uint32_t)(pPld->size + sizeof(SOMEIP_HEADER)),
            pSa->pSvc->cfg._config,
            pProtectedData,
            sizeof(SOMEIP_HEADER));
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Payload Protected");
        pPld->size += pSa->pSvc->cfg._config.e2eHeader;
        pPld->pData = pProtectedData;
        free(pBuf);
    }

    // check for security and modify the pPld as required
    SOMEIP_LOG(SOMEIP_LOG_INFO, "ServApp | servAppNotify - Check if authentication is needed");
    bool bIsSecured = secoc_is_msg_secured(serv, ev, pSn->pEpn->port);
    if (bIsSecured) {
        /*check if security is needed and update payload accordingly*/
        uint32_t secBufSize = pPld->size + secoc_wrapper_getHeaderSize(serv, ev);
        uint8_t* pSecBuf = malloc(secBufSize);
        if (NULL == pSecBuf) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc send buffer");
            return ERROR;
        }
        bool bAuthResult = secoc_wrapper_authenticate(serv, ev, pPld->pData, pPld->size, pSecBuf, &secBufSize);

        if (bAuthResult) {
            pPld->pData = pSecBuf;
            pPld->size = secBufSize;
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SECOC | Failed to create secured pdu");
            return ERROR;
        }
    }

    rc = servAppEvSet(pSa, pSn, pEvN, pPld);

    return rc;
}

/*******************************************************************************
 *
 * servAppSendGroupEvent - send events LCL_CMD types to router manager
 *
 * This routine is used to send LCL_CMD types to event group via router manager for
 * the specified event group
 *
 * RETURNS: STATUS returned by servAppNotifyRouterMan()
 */

STATUS servAppSendGroupEvent(SRVC_NODE* pSn, EVGR_NODE* pEvGrN, LCL_CMD cmd)
{
    STATUS rc;
    EVGR_ENTRY ee;
    SUBS_CLNT* pSubInfo;
    SERVICE_APPLICATION* pSa;

    pSubInfo = &pEvGrN->pInfo->subInfo;
    pSubInfo->clnt = pSn->pSvc->clntId;
#if SOMEIP_USE_RM_COM /* no endpoint in service application */
    pSubInfo->loc = ENDP_LOCAL;
    pSubInfo->addr = pSn->pEpn->lAddr;
    pSubInfo->proto = (SD_OPTION_PROTO)pSn->protocol;
    pSubInfo->port = pSn->pEpn->port;
#else
    pSubInfo->loc = pSn->pEpn->type;
    pSubInfo->addr = pSn->pEpn->lAddr;
    pSubInfo->proto = (SD_OPTION_PROTO)pSn->pEpn->lAddr.protocol;
    pSubInfo->port = pSn->pEpn->port;
#endif

    ee.evgr = pEvGrN->pInfo->id;
    pSa = (SERVICE_APPLICATION*)pSn->pSvc->pParent;
    rc = servAppNotifyRouterMan(pSa, pSn, cmd, &ee, &pEvGrN->pInfo->subInfo);

    return rc;
}

/*******************************************************************************
 *
 * servAppClntCheckServSub - check service subscriptions on client side
 *
 * This routine is used to handle the subscriptions on the specified requested
 * service. When the service is available send "subscribe" for all requested
 * event groups.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 */

LOCAL STATUS servAppClntCheckServSub(SRVC_NODE* pSn, BOOL isAvail)
{
    STATUS rc;
    EVGR_NODE* pEvGrN = NULL;

    if (isAvail) {
        SLIST_FOREACH(pEvGrN, &pSn->evGrList, node)
        {
            if (pEvGrN->pInfo->state == SUBS_STATE_PENDING) {
                rc = servAppSendGroupEvent(pSn, pEvGrN, LCL_CMD_SUB_EVGR);
                if (rc != OK) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Can not send subscribe for event group "
                        "[0x%04X]",
                        pEvGrN->pInfo->id);
                    return ERROR;
                }
            }
        }
    }
    return OK;
}

/*******************************************************************************
 *
 * servAppServRegSubClient - server register subscribed client to event group
 *
 * This routine is used to handle the subscription of a specific client to server
 * offering an event inside an event group. Create subscription node and create
 * notification path.
 *
 * RETURNS: STATUS
 * - ERROR - cannot add subscription of the client
 * - OK - operation succeeded
 */

LOCAL STATUS
servAppServRegSubClient(SRVC_NODE* pSn, EVGR_NODE* pEgn, ADDR_INFO* pAddr, CLIENT clnt, ENDP_TYPE loc, EVGR_ENTRY* pEe)
{
    STATUS rc;
    SERVICE_APPLICATION* pSa;
    SUBS_NODE* pSbn;
    uint16_t port = PORT_INVALID;
    SUBS_CLNT subInfo;

    if (NULL == pAddr) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Null pointer(s) passed as parameter(s) to ServRegSubClient");
        return ERROR;
    }

    pSa = (SERVICE_APPLICATION*)pSn->pSvc->pParent;
    subInfo.clnt = clnt;
    subInfo.addr = *pAddr;
    subInfo.loc = loc;

    if (loc == ENDP_LOCAL) {
        port = clnt;
    } else {
        port = htons(((struct sockaddr_in*)(&pAddr->addr))->sin_port);
    }
    subInfo.port = port;
    subInfo.proto = (SD_OPTION_PROTO)pAddr->protocol;

    if (NULL == pEgn) {
        (void)servAppNotifyRouterMan(pSa, pSn, LCL_CMD_SUB_EVGR_NACK, pEe, (void*)&subInfo);
        return ERROR;
    }

    pSbn = svcSrvFindEvgrSub(&pEgn->pInfo->subsList, &subInfo);

    if (SOMEIP_SD_TTL_EXP != pEe->ttl) {
        /* subscribe event group */

        if (NULL != pSbn) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Client already subscribed to Service [0x%04X:0x%04X]", pSn->serv, pSn->inst);
            return OK;
        }

        pSbn = svcSrvAddSubs(pSn, pEgn, &subInfo);
        if (NULL == pSbn) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG,
                "Can not create subscription client on server to "
                "Service [0x%04X:0x%04X]",
                pSn->serv,
                pSn->inst);
            (void)servAppNotifyRouterMan(pSa, pSn, LCL_CMD_SUB_EVGR_NACK, (void*)pEe, (void*)&subInfo);
            return ERROR;
        }
        rc = servAppNotifyRouterMan(pSa, pSn, LCL_CMD_SUB_EVGR_ACK, (void*)pEe, (void*)&subInfo);
        if (OK != rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not notify RM SUBACK");
            svcSrvRemSubs(pSn, pEgn, pSbn);
            return ERROR;
        }

        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Subscription accepted on Service [0x%04X:0x%04X]", pSn->serv, pSn->inst);
        return OK;
    } else {
        /* stop subscribe event group */

        if (NULL == pSbn) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Client not subscribed to Service [0x%04X:0x%04X]", pSn->serv, pSn->inst);
            return OK;
        }

        svcSrvRemSubs(pSn, pEgn, pSbn);
    }

    return OK;
}

#if SOMEIP_USE_RM_COM /* RouterManager as proxy */

/*******************************************************************************
 *
 * servAppSendProxy - service application send message via RouterManager
 *
 * This routine is used to send a message to pair service, either locally or over
 * the network. The RouterManager is used as proxy for any kind of setup.
 *
 * RETURNS: STATUS
 * - ERROR - unknown message type or can not send to RouterManager
 * - OK - operation succeeded
 */

LOCAL STATUS servAppSendProxy(SERVICE_APPLICATION* pSa, SOMEIP_MESSAGE* pMsg)
{
    uint32_t sz;
    uint8_t* pBuf;
    uint8_t* pPos;
    STATUS rc;

    sz = sizeof(SOMEIP_HEADER) + pMsg->pPld->size;
    pBuf = malloc(sz);
    if (NULL == pBuf) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SA send proxy mem alloc ERROR !");
        return ERROR;
    }

    pPos = pBuf; /* fill in data to be sent: control + header + data */

    memcpy(pPos, pMsg->pHdr, sizeof(SOMEIP_HEADER));
    pPos += sizeof(SOMEIP_HEADER);
    memcpy(pPos, pMsg->pPld->pData, pMsg->pPld->size);

    rc = localClientEndpointSend(pSa->pLclClntRMEndp, pBuf, sz);
    return rc;
}

/*******************************************************************************
 *
 * servAppRmNotifFillEvHnd - fill event group entry in RM notification
 *
 * Fill RM notification buffer with the event group, depending on specified
 * command.
 *
 * RETURNS: N/A
 */

LOCAL uint32_t servAppRmNotifFillEvHnd(LCL_CMD cmd, uint8_t* pPos, LCL_EV_HND* pEvHnd, SOMEIP_MESSAGE* pMsg)
{
    uint32_t sz = 0; /* filled bytes */

    pEvHnd->cmd = cmd;
    memcpy(pPos, pEvHnd, sizeof(LCL_EV_HND));
    sz = sizeof(LCL_EV_HND);
    pPos += sz;

    if (NULL != pMsg) {
        memcpy(pPos, pMsg->pPld->pData, pMsg->pPld->size);
        sz += pMsg->pPld->size;
    }

    return sz;
}

#endif /* SOMEIP_USE_RM_COM */
