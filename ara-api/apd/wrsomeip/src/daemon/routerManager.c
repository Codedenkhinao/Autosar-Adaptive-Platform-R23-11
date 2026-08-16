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

#include <stdio.h>
#include <stdlib.h> /* for dynamic memory management */
#include <netdb.h>

#include <string.h>
#include <wrsomeip/someipTypes.h>
#include <wrsomeip/eventGroupEntryType.h>
#include <wrsomeip/routerManager.h>
#include <wrsomeip/serviceList.h>
#include <wrsomeip/someipSerial.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>
#ifndef SOMEIP_LOCAL_LOGGING_ONLY
#    include <dlt/dlt.h>
#endif
#include <pthread.h>
#include <mqueue.h>

/* defines */

#ifdef SOMEIP_RM_DBG_ON

#    define SOMEIP_DBG_INIT 0x00000001
#    define SOMEIP_DBG_LOCAL_COM 0x00000002
#    define SOMEIP_DBG_TX 0x00000004
#    define SOMEIP_DBG_RX 0x00000008
#    define SOMEIP_DBG_MSG 0x00000010
#    define SOMEIP_DBG_LOCAL_COM_BUF 0x00000020
#    define SOMEIP_DBG_SERV 0x00000040
#    define SOMEIP_DBG_CFG 0x00000080
#    define SOMEIP_DBG_SEND 0x00000100
#    define SOMEIP_DBG_NOTIF 0x00000200
#    define SOMEIP_DBG_RECV 0x00000400
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t routerManagerDbgMask = SOMEIP_DBG_INIT | SOMEIP_DBG_LOCAL_COM | SOMEIP_DBG_RX | SOMEIP_DBG_TX
    | SOMEIP_DBG_MSG | SOMEIP_DBG_SERV | SOMEIP_DBG_CFG | SOMEIP_DBG_SEND | SOMEIP_DBG_NOTIF | SOMEIP_DBG_RECV
    | SOMEIP_DBG_OFF;

#    define SOMEIP_DBG(mask, ...)                                 \
        if ((routerManagerDbgMask & mask) != SOMEIP_DBG_OFF) {    \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__); \
        }
#    define isDbg(mask) (routerManagerDbgMask & mask)
#else
#    define SOMEIP_DBG(mask, ...)
#    define isDbg(mask) FALSE
#endif /* SOMEIP_RM_DBG_ON */

#define MAX_REG_EVENTS 255
#define SD_ALL_INSTANCES 0xFFFF
#define ACK_TO_ALL_CLIENTS FALSE
#define EVENT_GROUP_UNKNOWN 0xFFFF

#define SOCK_ADDR_IN_PTR(sa) ((struct sockaddr_in*)(sa))
#define SOCK_ADDR_IN_ADDR(sa) SOCK_ADDR_IN_PTR(sa)->sin_addr
#define SOCK_ADDR_IN6_PTR(sa) ((struct sockaddr_in6*)(sa))
#define SOCK_ADDR_IN6_ADDR(sa) SOCK_ADDR_IN6_PTR(sa)->sin6_addr

#define ALIVE_TIMER_INIT 0x1C1C
#define ALIVE_TIMER_RESET 0xC1C1

/* forward declarations */

LOCAL void routerManagerLocalCallbackRun(void* pItsApp, uint8_t* pBuf, uint32_t len);
LOCAL STATUS routerMaganerProcClnt(ROUTER_MANAGER* pRm, CLIENT clnt);
LOCAL void routerManagerProcServDisc(ROUTER_MANAGER* pRm, uint8_t* pData, uint32_t len);
LOCAL void routerManagerUdpRcvCbk(UDP_SRV_EPOINT* pSrvEp, uint8_t* pData, int len);
LOCAL void routerManagerProcEvgEntry(ROUTER_MANAGER* pRm, SOMEIP_HEADER* pHdr, uint8_t* pData, uint32_t length);
LOCAL STATUS routerManagerInitRouting(ROUTER_MANAGER* pRm);
LOCAL STATUS routerManagerProcServEntry(ROUTER_MANAGER* pRm, SERV_ENTRY* pSe, OPT_LST* pOptLst, CLIENT clnt);
LOCAL STATUS routerManagerCreateOptionsList(uint8_t* pBuf, SD_OP_NO opNo, OPT_LST* optLst, uint32_t len);
LOCAL STATUS routerManagerOfferToRequester(ROUTER_MANAGER* pRm, serviceNode* pSnOff, serviceNode* pSnReq);
LOCAL uint32_t routerManagerCheckRequesters(ROUTER_MANAGER* pRm, serviceNode* pSnOff);
LOCAL uint32_t routerManagerCheckOffers(ROUTER_MANAGER* pRm, serviceNode* pSnReq);
LOCAL void routerManagerPingListCleanUp(ROUTER_MANAGER* pRm);
LOCAL UDP_SRV_EPOINT* routerManagerNewSdEp(ROUTER_MANAGER* pRm, BOOL bMast);
LOCAL RM_SUBS_NODE* routerManagerSubFindByEP(serviceNode* pSn, EVGR_ENTRY* pEe, OPT_LST* pOptLst);
LOCAL RM_SUBS_NODE* routerManagerSubFindByCnt(serviceNode* pSn, EVGR_ENTRY* pEe);
LOCAL RM_SUBS_NODE* routerManagerSubFind(serviceNode* pSn, EVGR_ENTRY* pEe, OPT_LST* pOptLst);
LOCAL RM_SUBS_NODE* routerManagerSubAdd(serviceNode* pSn, EVGR_ENTRY* pEe, CLIENT clnt, OPT_LST* pOptLst);
LOCAL void routerManagerSubRem(serviceNode* pSn, RM_SUBS_NODE* pSubN);
LOCAL SUBS_STATE routerManagerProcEvgrSub(ROUTER_MANAGER* pRm, EVGR_ENTRY* pEe, OPT_LST* pOptLst, CLIENT clnt);
LOCAL STATUS routerManagerSubForward(ROUTER_MANAGER* pRm,
    EVGR_ENTRY* pEe,
    OPT_LST* pOptLst,
    CLIENT src,
    CLIENT dest,
    serviceNode* pSnOff);
LOCAL void routerManagerClrOpLst(OPT_LST* pOptLst);
LOCAL STATUS routerManagerSendProxy(ROUTER_MANAGER* pRm, uint8_t* pBuf, uint32_t len, CLIENT dest);
LOCAL STATUS routerManagerResubRmt(ROUTER_MANAGER* pRm, serviceNode* pSn);

#if SOMEIP_USE_RM_COM /* communication via Router Manager */
LOCAL void routerManagerProcMsg(ROUTER_MANAGER* pRm, uint8_t* pBuf, uint32_t len);
LOCAL SRVC_NODE* routerManagerOfferServ(ROUTER_MANAGER* pRm,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer,
    CLIENT clnt);
LOCAL STATUS routerManagerStopOfferServ(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst);
LOCAL SRVC_NODE* routerManagerRequestServ(ROUTER_MANAGER* pRm,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer,
    CLIENT clnt);
LOCAL STATUS routerManagerReleaseServ(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst);
LOCAL STATUS routerManagerServAddIpOp(SRVC_NODE* pSn, OPT_LST* pOptLst);
LOCAL void routerManagerHndCbkMsg(SRVC_NODE* pSn, SOMEIP_MESSAGE* pMsg);
LOCAL STATUS routerManagerClntEpAttach(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, serviceNode* pSnOff);
LOCAL STATUS routerManagerMsgNtoH(SOMEIP_MESSAGE* pMsg);
LOCAL SOMEIP_MESSAGE* routerManagerCreateLclMsg(uint8_t* pBuf, uint32_t len);
LOCAL STATUS routerManagerSend(ROUTER_MANAGER* pRm, SOMEIP_MESSAGE* pMsg);
LOCAL STATUS routerManagerServEpSend(ROUTER_MANAGER* pRm, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn);
LOCAL STATUS routerManagerClntEpSend(ROUTER_MANAGER* pRm, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn);
LOCAL void routerManagerProcEvHnd(ROUTER_MANAGER* pRm, uint8_t* pData, uint32_t len);
LOCAL STATUS
routerManagerOfferEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr, BOOL isField);
LOCAL STATUS routerManagerStopOfferEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr);
LOCAL STATUS
routerManagerRequestEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr, BOOL isField);
LOCAL STATUS routerManagerReleaseEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr);
LOCAL STATUS
routerManagerSubscribe(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVGR evgr, MAJOR_VERSION majVer, EVENT ev);
LOCAL STATUS routerManagerUnsubscribe(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVGR evgr);
LOCAL STATUS routerManagerNotify(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, SOMEIP_PAYLOAD* pPld);
LOCAL STATUS routerManagerEvSet(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, EV_NODE* pEvn, SOMEIP_PAYLOAD* pPld);
LOCAL STATUS
routerManagerEvSendToSub(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, EV_NODE* pEvn, EVGR_NODE* pEgn, SUBS_NODE* pSbn);
LOCAL STATUS routerManagerEvSend(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, EV_NODE* pEvn);
LOCAL STATUS routerManagerRegSubClient(ROUTER_MANAGER* pRm, EVGR_ENTRY* pEe, OPT_LST* pOptLst, RM_SUBS_NODE* pSubN);
#endif

/*******************************************************************************
 *
 * routerManagerNew - allocate new router manager
 *
 * This routine allocates and initializes a new router manager:
 * - create local server endpoint for local commution with service app
 * - create UDP server endpoint for incoming and outgoing SOME/IP-SD network
 * messages (2 sockets are created, one bound to multicast address and the other
 * to the unicast address)
 *
 * RETURNS: pointer to the new router manager
 */

ROUTER_MANAGER* routerManagerNew(void)
{
    ROUTER_MANAGER* pRm;
    LCL_SRV_EPOINT* pLclSrvEp;
    UDP_SRV_EPOINT* pEp;
    SERVICE_DISCOVERY* pSd;
    STATUS rc;
    const char* pCfgPath;

    pRm = (ROUTER_MANAGER*)malloc(sizeof(ROUTER_MANAGER));
    if (pRm == NULL) {
        return NULL;
    }

    pRm->pSvc = someipSvcNew(FALSE);
    if (NULL == pRm->pSvc) {
        routerManagerDelete(pRm);
        return NULL;
    }
    pRm->pSvc->pParent = pRm;
#if SOMEIP_USE_RM_COM
    pRm->pSvc->pCbkMsg = routerManagerHndCbkMsg;
#endif

    /* load configuration */

    pCfgPath = getenv(WRSOMEIP_ENV_CONFIG_PATH);
    if (pCfgPath == NULL) /* load default path */
    {
        pCfgPath = SOMEIP_CFG_FILE_PATH_DEF;
        SOMEIP_DBG(SOMEIP_DBG_CFG,
            "WRSOMEIP - no configuration file is "
            "provided. Using default configuration file: " SOMEIP_CFG_FILE_PATH_DEF);
    }
    rc = someipLoadRouterConfiguration(&pRm->pSvc->cfg, pCfgPath);
    if (OK != rc) {
        SOMEIP_DBG(SOMEIP_DBG_CFG, "WRSOMEIP - could not load configuration");
        routerManagerDelete(pRm);
        return NULL;
    }
    pRm->pSvc->clntId = SOMEIP_CLIENT_INVALID;

    someipLoggerRegApp(SOMEIP_DAEMON_APP_ID);
    someipLoggerRegCtx(SOMEIP_DAEMON_APP_ID);

    /* local endpoint through AF_LOCAL socket for local communication */

    pLclSrvEp = localServerEndpointNew();

    if (pLclSrvEp == NULL) {
        routerManagerDelete(pRm);
        return NULL;
    }

    pLclSrvEp->pItsApp = (void*)pRm;
    pLclSrvEp->pCbkRtn = routerManagerLocalCallbackRun;
    pRm->pLclSrvEp = pLclSrvEp;
    SLIST_INIT(&pRm->pngLst);

    memset(pRm->pLclClntEp, 0, SOMEIP_CLIENT_MAX * sizeof(void*));

    /* new SOME/IP-SD if feature is enabled */

    if (pRm->pSvc->cfg.sdEn) {
        pSd = servDiscNew((void*)pRm);
        if (pSd == NULL) {
            routerManagerDelete(pRm);
            return NULL;
        }
        pSd->pCfg = &pRm->pSvc->cfg;
        pRm->pSd = pSd;

        pEp = routerManagerNewSdEp(pRm, TRUE); /* create multicast SD endpoint */
        if (pEp == NULL) {
            routerManagerDelete(pRm);
            return NULL;
        }
        pRm->pSdSrvEpM = pEp;

        pEp = routerManagerNewSdEp(pRm, FALSE); /* create unicast SD endpoint */
        if (pEp == NULL) {
            routerManagerDelete(pRm);
            return NULL;
        }
        pRm->pSdSrvEpU = pEp;
    }

    return pRm;
}

/*******************************************************************************
 *
 * routerManagerPingListCleanUp - delete all ping nodes
 *
 * This routine cleans up the ping list.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerPingListCleanUp(ROUTER_MANAGER* pRm)
{
    PING_NODE* ping_node;
    while (!SLIST_EMPTY(&(pRm->pngLst))) {
        ping_node = SLIST_FIRST(&(pRm->pngLst));
        SLIST_REMOVE_HEAD(&(pRm->pngLst), node);
        if (ping_node->pingTmr != NULL) {
            timerCancel(ping_node->pingTmr);
            timerDelete(ping_node->pingTmr);
        }
        free(ping_node);
    }
}

/*******************************************************************************
 *
 * routerManagerDelete - delete router manager
 *
 * This routine cleans up the configured endpoints and frees the allocated
 * memory.
 *
 * RETURNS: N/A
 */

void routerManagerDelete(ROUTER_MANAGER* pRm)
{
    CLIENT client;

    routerManagerPingListCleanUp(pRm);

    if (NULL != pRm->pSvc) {
        someipSvcDelete(pRm->pSvc);
    }

    if (pRm->pSd != NULL) /* free Service Discovery if enabled */
    {
        servDiscDelete(pRm->pSd);
    }

    if (pRm->pLclSrvEp != NULL) {
        localServerEndpointStop(pRm->pLclSrvEp);
        if (pthread_join(pRm->thrIdLocalEpRcv, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not join local endpoint thread.");
        }
        localServerEndpointDelete(pRm->pLclSrvEp);
    }

    if (pRm->pSdSrvEpU != NULL) {
        udpServerEndpointStop(pRm->pSdSrvEpU);
        if (pthread_join(pRm->thrIdUdpEpRcvU, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not join udp endpoint thread.");
        }
        udpServerEndpointDelete(pRm->pSdSrvEpU);
    }

    if (pRm->pSdSrvEpM != NULL) {
        udpServerEndpointStop(pRm->pSdSrvEpM);
        if (pthread_join(pRm->thrIdUdpEpRcvM, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not join udp endpoint thread.");
        }
        udpServerEndpointDelete(pRm->pSdSrvEpM);
    }

    for (client = 0; client < SOMEIP_CLIENT_MAX; client++) {
        localClientEndpointDelete(pRm->pLclClntEp[client]);
    }

    serviceListDestroy(pRm->pOffServ);
    serviceListDestroy(pRm->pReqServ);

    (void)pthread_mutex_destroy(&pRm->reqServMutex);
    (void)pthread_mutex_destroy(&pRm->offServMutex);

    someipLoggerUnregCtx(SOMEIP_DAEMON_APP_ID);
    someipLoggerUnregApp(SOMEIP_DAEMON_APP_ID);

    free(pRm);
}

/*******************************************************************************
 *
 * routerManagerCreate - create pipes for the router manager.
 *
 * This routine creates communication channels for endpoints.
 *
 * RETURNS: OK, or ERROR if the pipe could not be ready.
 */

STATUS routerManagerCreate(ROUTER_MANAGER* pRm)
{
    STATUS rc;

    pRm->id = SOMEIP_DAEMON_APP_ID;
    pRm->pLclSrvEp->id = pRm->id;

    rc = localServerEndpointCreate(pRm->pLclSrvEp);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create local listen endpoint.");
        return rc;
    }

    pRm->pOffServ = serviceListNew();
    if (pRm->pOffServ == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offered services list.");
        return ERROR;
    }

    pRm->pReqServ = serviceListNew();
    if (pRm->pReqServ == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create requested services list.");
        return ERROR;
    }

    pRm->ses = SOMEIP_SESSION_ID_INIT; /* initial session ID */

    if (pthread_mutex_init(&pRm->offServMutex, NULL) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to initialize mutex for offered services list from"
            " router manager");
        return ERROR;
    }

    if (pthread_mutex_init(&pRm->reqServMutex, NULL) != 0) {
        (void)pthread_mutex_destroy(&pRm->offServMutex);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Failed to initialize mutex for requested services list from"
            " router manager");
        return ERROR;
    }

    /* initialize SOME/IP-SD if feature is enabled */

    if (pRm->pSvc->cfg.sdEn) {
        rc = udpServerEndpointCreate(pRm->pSdSrvEpM);
        if (OK != rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create multicast UDP listen endpoint.");
            return rc;
        }

        rc = udpServerEndpointCreate(pRm->pSdSrvEpU);
        if (OK != rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create unicast UDP listen endpoint.");
            return rc;
        }

        if (pRm->pSd != NULL) {
            rc = servDiscInit(pRm->pSd); /* initialize SOME/IP-SD */
            if (rc != OK) {
                free(pRm->pSd);
                pRm->pSd = NULL;
            }
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * routerManagerStart - start router manager
 *
 * This routine listen on server endpoints waiting for messages.
 *
 * RETURNS: OK if router manager started successfully, ERROR or error code
 * otherwise.
 */

STATUS routerManagerStart(ROUTER_MANAGER* pRm)
{
    pthread_t threadID;
    int tStatus;
    STATUS rc = ERROR;

    SOMEIP_DBG(SOMEIP_DBG_INIT,
        "SOME-IP RM - start listening from local "
        "server endpoint");

    if (pRm->pSvc->cfg.sdEn) {
        /* start service discovery before start listening on endpoint */

        if (pRm->pSd != NULL) {
            rc = servDiscStart(pRm->pSd);
        }
        if (rc != OK) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not start SOME/IP-SD");
            return rc;
        }
    } else {
        /* start static routing from config */

        rc = routerManagerInitRouting(pRm);
        if (rc != OK) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not start static routing");
            return rc;
        }
    }

    tStatus = someipThreadCreate(&threadID, &localServerEndpointListenPThread, (void*)(pRm->pLclSrvEp), "sipLclSrv");
    if (tStatus != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Can't create thread listening from local server "
            "endpoint, err: %d",
            tStatus);
        return (STATUS)tStatus;
    } else {
        pRm->thrIdLocalEpRcv = threadID;
    }

    if (pRm->pSvc->cfg.sdEn) {
        SOMEIP_DBG(SOMEIP_DBG_INIT,
            "SOME-IP RM - start listening from "
            "multicast UDP Service Discovery");

        tStatus = someipThreadCreate(&threadID, &udpSrvEpLstnThrd, (void*)(pRm->pSdSrvEpM), "sipUDPSrvMcast");
        if (tStatus) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Can't create thread listening from multicast UDP "
                "Service Discovery, err: %d",
                tStatus);
            return (STATUS)tStatus;
        } else {
            pRm->thrIdUdpEpRcvM = threadID;
        }

        SOMEIP_DBG(SOMEIP_DBG_INIT,
            "SOME-IP RM - start listening from unicast "
            "UDP Service Discovery");
        tStatus = someipThreadCreate(&threadID, &udpSrvEpLstnThrd, (void*)(pRm->pSdSrvEpU), "sipUDPSrvUcas");
        if (tStatus) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Can't create thread listening from multicast UDP "
                "Service Discovery, err: %d",
                tStatus);
            return (STATUS)tStatus;
        } else {
            pRm->thrIdUdpEpRcvU = threadID;
        }
    }

    return OK;
}

/*******************************************************************************
 *
 * routerManagerAppAliveTmrHandler - timer expiration handler
 *
 * This routine is the callback executed when the timer for a service
 * application expires.
 * It notifies the timeout of a service application
 *
 * RETURNS: N/A
 */

static void routerManagerAppAliveTmrHandler(SOMEIP_TIMER* pTimer, void* pArg1)
{
    PING_NODE* pingNode;
    ROUTER_MANAGER* pRm;
    pingNode = (PING_NODE*)pArg1;
    pRm = pingNode->pRm;

    (void)pTimer;

    if (pingNode->isLcl == TRUE) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Local: Client: [0x%04X] timeout", pingNode->client);
    } else {
        SOMEIP_LOG(SOMEIP_LOG_INFO,
            "Remote: Client: [0x%04X] Service [0x%04X:0x%04X] timeout",
            pingNode->client,
            pingNode->sdService,
            pingNode->sdInstance);
    }

    localClientEndpointDelete(pRm->pLclClntEp[pingNode->client]);
    pRm->pLclClntEp[pingNode->client] = NULL;
    (void)timerCancel(pingNode->pingTmr);
    (void)timerDelete(pingNode->pingTmr);
    free(pingNode);
}

/*******************************************************************************
 *
 * routerManagerAppAliveSetTmr - timer set routine
 *
 * This routine starts a timer for a service
 * application.
 *
 * RETURNS: N/A
 */

static void routerManagerAppAliveSetTmr(PING_NODE* pingNode, int tmrPeriod)
{
    pingNode->pingTmr = timerCreate();
    if (pingNode->pingTmr == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SrvAppTimer: timerCreate failure");
        return;
    }
    timerConnect(pingNode->pingTmr, (SOMEIP_TIMER_CONNECT_FUNC)routerManagerAppAliveTmrHandler, (void*)pingNode);
    (void)timerSetTime(pingNode->pingTmr, tmrPeriod * SOMEIP_PING_PERIOD_MULT);
}

/*******************************************************************************
 *
 * routerManagerAppAliveResetTmr - timer reset routine
 *
 * This routine resets the timer when a service application notifies its
 * alive status
 *
 * RETURNS: N/A
 */

static void routerManagerAppAliveResetTmr(PING_NODE* pingNode, int tmrPeriod)
{
    (void)timerCancel(pingNode->pingTmr);
    (void)timerSetTime(pingNode->pingTmr, tmrPeriod * SOMEIP_PING_PERIOD_MULT);
}

/*******************************************************************************
 *
 * routerManagerAppAliveLst - checks for existent monitoring timers
 *
 * This routine checks whether or not a monitoring timer for a service
 * application exists and is running
 *
 * RETURNS: ALIVE_TIMER_RESET if the timer exists and needs a reset,
 * ALIVE_TIMER_INIT if the timer needs to be created and started,
 * ERROR for exceptional case where none of the requirements is met
 */

static int routerManagerAppAliveLst(ROUTER_MANAGER* pRm, CLIENT clnt, int tmrPeriod, PING_NODE* pingNode)
{
    BOOL srvAppinLst;
    BOOL pingTmrRst;
    srvAppinLst = TRUE;
    pingTmrRst = FALSE;

    if (SLIST_EMPTY(&pRm->pngLst)) {
        return ALIVE_TIMER_INIT;
    } else {
        SLIST_FOREACH(pingNode, &pRm->pngLst, node)
        {
            if (pingNode->isLcl == TRUE) {
                if (clnt == pingNode->client) {
                    routerManagerAppAliveResetTmr(pingNode, tmrPeriod);
                    return ALIVE_TIMER_RESET;
                } else {
                    srvAppinLst = FALSE;
                }
            } else {
                SD_SERVICE sdService;
                SD_INSTANCE sdInstance;
                sdService = pingNode->sdService;
                sdInstance = pingNode->sdInstance;

                if (clnt == pingNode->client && sdInstance == pingNode->sdInstance
                    && sdService == pingNode->sdService) {
                    routerManagerAppAliveResetTmr(pingNode, tmrPeriod);
                    return ALIVE_TIMER_RESET;
                } else {
                    srvAppinLst = FALSE;
                }
            }
        }
    }

    if (srvAppinLst == FALSE && pingTmrRst == FALSE) {
        return ALIVE_TIMER_INIT;
    }

    return ERROR;
}

/*******************************************************************************
 *
 * routerManagerAppAliveMonitor - service application alive monitoring system
 *
 * This function starts the cyclic checks for service applications in order
 * to be notified of their status.
 *
 * RETURNS: N/A
 */

static STATUS routerManagerAppAliveMonitor(ROUTER_MANAGER* pRm,
    CLIENT clnt,
    int tmrPeriod,
    SD_SERVICE sdService,
    SD_INSTANCE sdInstance,
    BOOL isLcl)
{
    PING_NODE* pingNode;
    int srvAppSts;
    pingNode = (PING_NODE*)malloc(sizeof(PING_NODE));
    if (pingNode == NULL) {
        return ERROR;
    }

    pingNode->client = clnt;
    pingNode->sdService = sdService;
    pingNode->sdInstance = sdInstance;
    pingNode->isLcl = isLcl;

    srvAppSts = routerManagerAppAliveLst(pRm, clnt, tmrPeriod, pingNode);

    switch (srvAppSts) {
    case ALIVE_TIMER_INIT:
        SLIST_INSERT_HEAD(&pRm->pngLst, pingNode, node);
        pingNode->pRm = (ROUTER_MANAGER*)pRm;
        routerManagerAppAliveSetTmr(pingNode, tmrPeriod);
        break;

    case ALIVE_TIMER_RESET:
        if (isLcl == TRUE) {
            SOMEIP_LOG(SOMEIP_LOG_INFO, "Local: Ping from Client: [0x%04X]", clnt);
        } else {
            SOMEIP_LOG(SOMEIP_LOG_INFO,
                "Remote: Ping from Client [0x%04X] service "
                "[0x%04X:0x%04X]",
                clnt,
                sdService,
                sdInstance);
        }
        break;

    case ERROR:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Alive Monitoring error");
        break;

    default:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Alive Monitoring system unknown issue");
    }
    free(pingNode);
    return OK;
}

/*******************************************************************************
 *
 * routerManagerLocalCallbackRun - message callback.
 *
 * This function is called from localServiceEndpoint each time a new message
 * arrives to the endpoint.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerLocalCallbackRun(void* pItsApp, uint8_t* pBuf, uint32_t len)
{
    ROUTER_MANAGER* pRm;
    uint8_t* pPos;
    SOMEIP_HEADER* pHdr;

    if (isDbg(SOMEIP_DBG_LOCAL_COM_BUF)) {
        someipBufferPrint("Local rx", pBuf, len, PRINT_MODE_HEX);
    }

    pPos = pBuf;

    pHdr = (SOMEIP_HEADER*)pPos;
    pPos += sizeof(SOMEIP_HEADER);

    pRm = (ROUTER_MANAGER*)pItsApp;
    if (routerMaganerProcClnt(pRm, pHdr->client) != OK) {
        return;
    }

    if ((pHdr->service == SOMEIP_SD_SERVICE) && (pHdr->method == SOMEIP_SD_METHOD)) {
        routerManagerProcServDisc(pRm, pBuf, len);
    } else if ((pHdr->service == SOMEIP_SD_SERVICE) && (pHdr->method == SOMEIP_SD_PING)) {
#ifdef SOMEIP_LOC_SVC_MON
        routerManagerAppAliveMonitor(pRm, pHdr->client, SOMEIP_PING_PERIOD_MSEC, pHdr->service, pHdr->instance, TRUE);
#endif
    }
#if SOMEIP_USE_RM_COM /* com via RM */
    else if ((pHdr->service == SOMEIP_SD_SERVICE) && (pHdr->method == SOMEIP_SD_EV_HND)) {
        routerManagerProcEvHnd(pRm, pBuf, len);
    }
#endif
    else {
#if SOMEIP_USE_RM_COM /* com via RM */
        routerManagerProcMsg(pRm, pBuf, len);
#else
        SOMEIP_LOG(SOMEIP_LOG_DEBUG,
            "RM - unsupported message [0x%04X:0x%04X:0x%04X:0x%02X]",
            pHdr->service,
            pHdr->instance,
            pHdr->method,
            pHdr->msgType);
#endif
    }
    return;
}

/*******************************************************************************
 *
 * routerManagerSDEvMessageProcess - process SOME/IP-SD event message
 *
 * This function is used to process SOME/IP-SD event message. Create option list
 * from the received buffer
 * 1. SUBSCRIBE
 * - SUBS_STATE_ACK and SUBS_STATE_NACK respond back to the subscribing service
 * application.
 * - SUBS_STATE_IN_PROG don't response to the subscriber until offering
 * application si responding.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerProcEvgEntry(ROUTER_MANAGER* pRm, SOMEIP_HEADER* pHdr, uint8_t* pBuf, uint32_t length)
{
    EVGR_ENTRY* pEe;
    OPT_LST optLst;
    SUBS_STATE subState;
    uint8_t* pPos;
    uint32_t remain;

    pPos = pBuf;
    pEe = (EVGR_ENTRY*)pPos;
    pPos += sizeof(EVGR_ENTRY);

    if ((uint32_t)(pPos - pBuf) < length) {
        remain = (uint32_t)(length - (pPos - pBuf));
    } else {
        remain = 0;
    }

    if (OK != routerManagerCreateOptionsList(pPos, pEe->noOp1, &optLst, remain)) {
        /* Event group subscribe can be issued without endpoint option */

        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "SOME/IP-RM: EvGr can not create option list "
            "[0x%04X:0x%04X]",
            pEe->service,
            pEe->instance);
    }

    subState = routerManagerProcEvgrSub(pRm, pEe, &optLst, pHdr->client);
    (void)subState;

    return;
}

/*******************************************************************************
 *
 * routerManagerUdpRcvCbk - message received handler
 *
 * This is routine is used to notify message event.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerUdpRcvCbk(UDP_SRV_EPOINT* pSrvEp, uint8_t* pBuf, int len)
{
    char addrStr[SOMEIP_IP_ADR_STR_LEN] = {0};
    ROUTER_MANAGER* pRm;
    SERVICE service;
    METHOD method;
    STATUS rc;

    pRm = (ROUTER_MANAGER*)pSrvEp->pItsApp;

    (void)someipGetIpStr(&pSrvEp->lAddr.addr, addrStr, SOMEIP_IP_ADR_STR_LEN);
    SOMEIP_DBG(SOMEIP_DBG_RX,
        "SOME/IP-RM: Message received from client, "
        "pData [%p] len [%d], on addr [%s]",
        pBuf,
        len,
        addrStr);

    /* validate and decode received message */

    if (len < SOMEIP_HEADER_SIZE) {
        return;
    }

    /* discard non SOME/IP-SD messages */

    service = ReadUint16BigEndian(pBuf, SOMEIP_SERVICE_POS_MIN);
    method = ReadUint16BigEndian(pBuf, SOMEIP_METHOD_POS_MIN);

    if ((service != SOMEIP_SD_SERVICE) || (method != SOMEIP_SD_METHOD)) {
        SOMEIP_DBG(SOMEIP_DBG_RX, "[RM] Discard non SOME/IP-SD message");
        return;
    }

    /* discard self messages */

    if (pSrvEp->fromAddr.family == pSrvEp->lAddr.family) {
        if (pSrvEp->fromAddr.family == AF_INET) {
            if (SOCK_ADDR_IN_ADDR(&pSrvEp->fromAddr.addr).s_addr == SOCK_ADDR_IN_ADDR(&pSrvEp->lAddr.addr).s_addr) {
                SOMEIP_DBG(SOMEIP_DBG_RX, "[RM] Discard SOME/IP-SD IPv4 self message");
                return;
            }
        } else if (pSrvEp->fromAddr.family == AF_INET6) {
            if (!memcmp((char*)&(SOCK_ADDR_IN6_ADDR(&pSrvEp->fromAddr.addr)),
                    (char*)&(SOCK_ADDR_IN6_ADDR(&pSrvEp->lAddr.addr)),
                    sizeof(SOCK_ADDR_IN6_ADDR(&pSrvEp->fromAddr.addr)))) {
                SOMEIP_DBG(SOMEIP_DBG_RX, "[RM] Discard SOME/IP-SD IPv6 self message");
                return;
            }
        } else {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "[RM] Bad address family.");
            return;
        }
    }

    /* server is listening only on SD multicast and node unicast addresses */

    rc = servDiscOnMessage(pRm->pSd, pBuf, len, &pSrvEp->lAddr, &pSrvEp->fromAddr);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM could not process message on service disovery");
    }
}

/*******************************************************************************
 *
 * routerManagerInitRouting - initialize static routing
 *
 * When SOME/IP-SD is disable use static routing information based on
 * configuration:
 * - get each remote services
 * - create remote service entry
 *
 * TODO: feature implementation of static routing
 *
 * RETURNS: N/A
 */

LOCAL STATUS routerManagerInitRouting(ROUTER_MANAGER* pRm)
{
    (void)pRm;

    return OK;
}

/*******************************************************************************
 *
 * routerManagerGetOfferService - get local offered services
 *
 * This routine will search for local offered services by passed parameters:
 * - service id - should be specified
 * - instance id - should be specified or 0xFFFF (for all instances)
 * - major version - should be specified or 0xFF (for any major version)
 * - minor version - should be specified or 0xFFFFFFFF (for any minor version)
 *
 * RETURNS: service list with all the found matching instances
 */

serviceList* routerManagerGetOfferService(ROUTER_MANAGER* pRm,
    SD_SERVICE service,
    SD_INSTANCE instance,
    SD_MAJOR_VERSION majorV,
    SD_MINOR_VERSION minorV)
{
    serviceList* pOffList;

    pOffList = serviceListGetLocalOfferServices(pRm->pOffServ, service, instance, majorV, minorV);

    return pOffList;
}

/*******************************************************************************
 *
 * routerManagerProcServEntry - process service entry
 *
 * This routine is used to process the service entry received locally from other
 * service application or remotely from other network nodes via service
 * discovery.
 *
 * RETURNS: service list with all the found matching instances
 */

LOCAL STATUS routerManagerProcServEntry(ROUTER_MANAGER* pRm, SERV_ENTRY* pSe, OPT_LST* pOptLst, CLIENT clnt)
{
    BOOL isLcl;
    serviceNode* pSnOff;
    serviceNode* pSnReq;
    OPT_LST* pOptLstSave;

    isLcl = (clnt != SOMEIP_CLIENT_INVALID);
    SOMEIP_DBG(SOMEIP_DBG_MSG,
        "SOME/IP-RM -> routerManagerProcServEntry "
        "entry [0x%04X:0x%04X] type [%d] TTL [%d] local [%d] clnt "
        "[0x%04X]",
        pSe->service,
        pSe->instance,
        pSe->type,
        pSe->ttl,
        isLcl,
        clnt);
    switch (pSe->type) {
    case SD_EN_OFFER_SERV:

        /*
         * Sync access to offers list because it's also read from
         * local EP callback (when local requests are received)
         *
         * routerManagerCheckOffers
         */

        pthread_mutex_lock(&pRm->offServMutex);
        pSnOff = serviceListFindServiceInstance(pRm->pOffServ, pSe, clnt);
#ifdef SOMEIP_REM_SVC_MON
        if (isLcl == FALSE) {
            routerManagerAppAliveMonitor(pRm, clnt, pSe->ttl, pSe->service, pSe->instance, FALSE);
        }
#endif
        if (SOMEIP_SD_TTL_EXP != pSe->ttl) {
#if SOMEIP_USE_RM_COM
            SRVC_NODE* pSn = NULL;

            if (isLcl) {
                STATUS rc;

                pSn = routerManagerOfferServ(pRm, pSe->service, pSe->instance, pSe->majVer, pSe->minVer, clnt);
                if (NULL == pSn) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Service [0x%04X:0x%04X] from client "
                        "[0x%04X] could not be offered",
                        pSe->service,
                        pSe->instance,
                        pSnOff->c);
                    pthread_mutex_unlock(&pRm->offServMutex);
                    return ERROR;
                }

                /* add IP option to options list */

                rc = routerManagerServAddIpOp(pSn, pOptLst);
                if (ERROR == rc) {
                    rc = routerManagerStopOfferServ(pRm, pSe->service, pSe->instance);
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Service [0x%04X:0x%04X] could not create "
                        "IP option ",
                        pSe->service,
                        pSe->instance);
                    pthread_mutex_unlock(&pRm->offServMutex);
                    return rc;
                }
                pSe->noOp1++;
            }
#endif
            if (NULL != pSnOff) {
                /* handle acknoledged subscribtions */

                if (!isLcl) {
                    routerManagerResubRmt(pRm, pSnOff);
                }

                pthread_mutex_unlock(&pRm->offServMutex);
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "Service [0x%04X:0x%04X] is "
                    "already registered local [%d] client [0x%04X!",
                    pSe->service,
                    pSe->instance,
                    pSnOff->isLocal,
                    pSnOff->c);

                /* clear option list if service is already registered */

                if (isLcl) {
                    routerManagerClrOpLst(pOptLst);
                }

                return OK;
            }

            /*
             * for local entries, options list is already allocated when
             * parsing local offer message.
             * for remote entries, duplicate options list because the
             * options list received from Service Discovery will be freed
             * on return by Service Discovery.
             */

            if (isLcl) {
                pOptLstSave = pOptLst;
            } else {
                pOptLstSave = serviceListDuplicateOptionsList(pOptLst);
            }

            pSnOff = serviceListSortInsert(pRm->pOffServ, pSe, clnt, pOptLstSave, isLcl);
#ifdef SOMEIP_SERV_LIST_DEBUG
            serviceListPrint(pRm->pOffServ);
#endif

#if SOMEIP_USE_RM_COM
            pSnOff->pSn = pSn; /* save service reference */
#endif

            pthread_mutex_unlock(&pRm->offServMutex);

            /* forward to Service Discovery only local offered srv */

            if ((pRm->pSd != NULL) && (pSnOff != NULL) && isLcl) {
                if (isLcl) {
                    STATUS rc;
                    rc = servDiscServiceOffer(pRm->pSd, pSe->service, pSe->instance, pSnOff);
                    if (OK != rc) {
                        SOMEIP_DBG(SOMEIP_DBG_MSG,
                            "SOME/IP-RM could not offer"
                            "on service discovery");
                        return rc;
                    }
                }

                /*
                 * send offer to local requesters: if there is no requester
                 * nothing to be done
                 */

                (void)routerManagerCheckRequesters(pRm, pSnOff);
            }
        } else {
            STATUS rc;

            if (NULL == pSnOff) {
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "Service [0x%04X:0x%04X] is not"
                    " available!",
                    pSe->service,
                    pSe->instance);
                pthread_mutex_unlock(&pRm->offServMutex);
                return ERROR;
            }

            if ((pSnOff->c != clnt) || (pSnOff->isLocal != isLcl)) {
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "Trying to remove service "
                    "[0x%04X:0x%04X] by not its owner local:"
                    "client [0x%04X]",
                    pSe->service,
                    pSe->instance,
                    pSnOff->c);
                pthread_mutex_unlock(&pRm->offServMutex);
                return ERROR;
            }

            pSnOff->s.ttl = 0;
            if (pRm->pSd != NULL) {
                if (isLcl) {
                    rc = servDiscServiceStopOffer(pRm->pSd, pSe->service, pSe->instance, pSnOff);
                    if (OK != rc) {
                        SOMEIP_DBG(SOMEIP_DBG_MSG,
                            "SOME/IP-RM could not stop"
                            "offer on service discovery");
                        pthread_mutex_unlock(&pRm->offServMutex);
                        return rc;
                    }
                }

                /* send stop offer to local requesters if there is no requester
                 * nothing to be done
                 */

                (void)routerManagerCheckRequesters(pRm, pSnOff);
            }
            rc = serviceListDeleteService(pRm->pOffServ, pSe);
            if (OK != rc) {
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "SOME/IP-RM could not delete"
                    "offered service from list");
                pthread_mutex_unlock(&pRm->offServMutex);
                return rc;
            }
#ifdef SOMEIP_SERV_LIST_DEBUG
            serviceListPrint(pRm->pOffServ);
#endif

#if SOMEIP_USE_RM_COM
            if (isLcl) {
                STATUS rc;

                rc = routerManagerStopOfferServ(pRm, pSe->service, pSe->instance);
                if (OK != rc) {
                    SOMEIP_DBG(SOMEIP_DBG_MSG,
                        "SOME/IP-RM could not stop"
                        "offer on service discovery");
                    pthread_mutex_unlock(&pRm->offServMutex);
                    return rc;
                }
            }
#endif
            pthread_mutex_unlock(&pRm->offServMutex);
        }
        break;
    case SD_EN_FIND_SERV:
        if (SD_ALL_INSTANCES != pSe->instance) {
#if SOMEIP_USE_RM_COM
            SRVC_NODE* pSn = NULL;
#endif

            /*
             * For local FIND first try to find the service locally, if not
             * found use Service Discovery to trigger FIND on the network.
             * update also the requested services list.
             * For remote FIND just check if service is offered locally and
             * respond back.
             * Remote FINDs should not reach this handling.
             */

            if (!isLcl) {
                return ERROR;
            }

#if SOMEIP_USE_RM_COM
            {
                pSn = routerManagerRequestServ(pRm, pSe->service, pSe->instance, pSe->majVer, pSe->minVer, clnt);

                if (NULL == pSn) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Service [0x%04X:0x%04X] from client [0x%04X] "
                        "could not be requested",
                        pSe->service,
                        pSe->instance,
                        clnt);
                    return ERROR;
                }
            }
#endif

            /*
             * Sync access to req list because it's also read from RM udp
             * EP callback (when remote offers are received)
             *
             * routerManagerCheckRequesters
             */

            pthread_mutex_lock(&pRm->reqServMutex);
            pSnReq = serviceListFindServiceInstance(pRm->pReqServ, pSe, clnt);
            if (NULL == pSnReq) {
                pSnReq = serviceListSortInsert(pRm->pReqServ, pSe, clnt, NULL, isLcl);
#ifdef SOMEIP_SERV_LIST_DEBUG
                serviceListPrint(pRm->pReqServ);
#endif
                if (pSnReq == NULL) {
                    pthread_mutex_unlock(&pRm->reqServMutex);
                    return ERROR;
                }
            }

#if SOMEIP_USE_RM_COM
            pSnReq->pSn = pSn; /* save service reference */
#endif

            pthread_mutex_unlock(&pRm->reqServMutex);

            /* try to find in the OFFER list local/remote */

            if (routerManagerCheckOffers(pRm, pSnReq) == 0) {
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "no local service found for "
                    "[0x%04X:0x%04X] -> trigger Service Discovery "
                    "to FIND on network client:[0x%04X]",
                    pSnReq->s.service,
                    pSnReq->s.instance,
                    clnt);

                /* local request are forwarded to Service Discovery */

                if (pRm->pSd != NULL) {
                    STATUS rc;
                    rc = servDiscServiceRequest(pRm->pSd, pSe->service, pSe->instance, pSnReq);
                    if (OK != rc) {
                        SOMEIP_DBG(SOMEIP_DBG_MSG,
                            "SOME/IP-RM could not "
                            "request service stop on service "
                            "discovery");
                        return rc;
                    }
                }
            }
        } else {
#if SOMEIP_USE_RM_COM
            STATUS rc;
            rc = routerManagerReleaseServ(pRm, pSe->service, pSe->instance);
            if (OK != rc) {
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "SOME/IP-RM could not release "
                    "service on service discovery");
                return rc;
            }
#endif

            /*
             * TODO: return a SD message containing all service instances
             * requested
             */
        }
        break;
    default:
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Unknown SD message type received: [0x%04X]", pSe->type);
        break;
    }

    return OK;
}

/*******************************************************************************
 *
 * routerManagerSdProcEntryOffer - process remote service entry
 *
 * This routine is used to process the offer entry received from remote nodes via
 * service discovery.
 *
 * RETURNS: service list with all the found matching instances
 */

STATUS routerManagerSdProcEntryOffer(ROUTER_MANAGER* pRm, SERV_ENTRY* pSe, OPT_LST* pOptLst, CLIENT clnt)
{
    return routerManagerProcServEntry(pRm, pSe, pOptLst, clnt);
}

/*******************************************************************************
 *
 * routerManagerCreateOptionsList - create options list
 *
 * This function is used to create Options List.
 *
 * RETURNS: options list for entry node
 */

LOCAL STATUS routerManagerCreateOptionsList(uint8_t* pBuf, SD_OP_NO opNo, OPT_LST* pOptLst, uint32_t len)
{
    OPTION_NODE* pLastNode;
    uint8_t optNumIdx;
    uint32_t pos;

    pos = 0;
    SLIST_INIT(pOptLst);
    pLastNode = NULL;
    optNumIdx = 0;

    while (optNumIdx < opNo) {
        OPTION* pSdEntryOp;
        OPTION* pOption;
        OP_IPV4_6* pIpv4Op;
        OP_CONFIG* pConfigOp;
        OPTION_NODE* pOpNode;

        if ((len - pos) < sizeof(OPTION)) {
            return ERROR;
        }

        pSdEntryOp = (OPTION*)(pBuf + pos);

        pOption = malloc(sizeof(OPTION));
        if (pOption == NULL) {
            return ERROR;
        }

        pos = pos + SOMEIP_SD_OPTION_FORMAT_SIZE;
        if ((pSdEntryOp->type == SD_OP_IP4_ENDPOINT) || (pSdEntryOp->type == SD_OP_IP6_ENDPOINT)
            || (pSdEntryOp->type == SD_OP_LOCAL)) {
            pIpv4Op = (OP_IPV4_6*)(pBuf + pos);
            memcpy(pOption, pSdEntryOp, SOMEIP_SD_OPTION_FORMAT_SIZE);
            pOption->pSpec = malloc(sizeof(OP_IPV4_6));
            if (pOption->pSpec == NULL) {
                free(pOption);
                return ERROR;
            }
            memcpy(pOption->pSpec, pIpv4Op, sizeof(OP_IPV4_6));
            pos = pos + sizeof(OP_IPV4_6);
        } else if (pSdEntryOp->type == SD_OP_CONFIGURATION) {
            pConfigOp = (OP_CONFIG*)(pBuf + pos);
            memcpy(pOption, pSdEntryOp, SOMEIP_SD_OPTION_FORMAT_SIZE);
            pOption->pSpec = malloc(sizeof(OP_CONFIG));
            if (pOption->pSpec == NULL) {
                free(pOption);
                return ERROR;
            }
            memcpy(pOption->pSpec, pConfigOp, sizeof(OP_CONFIG));
            pos = pos + sizeof(OP_CONFIG);
        }

        pOpNode = malloc(sizeof(OPTION_NODE));
        if (pOpNode == NULL) {
            free(pOption->pSpec);
            free(pOption);
            return ERROR;
        }

        pOpNode->pOption = pOption;
        SLIST_NEXT(pOpNode, node) = NULL;

        if (SLIST_EMPTY(pOptLst)) {
            SLIST_INSERT_HEAD(pOptLst, pOpNode, node);
        } else {
            SLIST_INSERT_AFTER(pLastNode, pOpNode, node);
        }

        pLastNode = pOpNode;
        optNumIdx++;
    }

    return OK;
}

/*******************************************************************************
 *
 * routerManagerOfferToRequester - send offer to requester
 *
 * This function is used to send offer entry to the specified requester.
 *
 * RETURNS: OK if message sent, ERROR if can not allocate message
 */

LOCAL STATUS routerManagerOfferToRequester(ROUTER_MANAGER* pRm, serviceNode* pSnOff, serviceNode* pSnReq)
{
    const uint32_t sz = SOMEIP_MAX_LOC_MSG_SIZE;
    uint8_t* pBuf = calloc(sz, sizeof(uint8_t));
    if (NULL == pBuf) {
        return ERROR;
    }

    uint8_t* pPos = pBuf; /* fill in data to be sent: control + header + data */

    SOMEIP_HEADER* pHdr = (SOMEIP_HEADER*)pPos;
    pPos += sizeof(SOMEIP_HEADER);
    pHdr->service = SOMEIP_SD_SERVICE;
    pHdr->method = SOMEIP_SD_METHOD;
    pHdr->length = SOMEIP_RES_LEN_MAX;
    pHdr->client = pSnOff->c;
    pHdr->session = SOMEIP_SESSION_ID_INIT;
    pHdr->protVer = SOMEIP_PROTOCOL_VERSION;
    pHdr->ifaceVer = SOMEIP_INTERFACE_VERSION;
    pHdr->msgType = E_NOTIFICATION;
    pHdr->retCode = E_OK;

    (void)memcpy(pPos, &pSnOff->s, sizeof(SERV_ENTRY));
    pPos += sizeof(SERV_ENTRY);

#if SOMEIP_USE_RM_COM
    {
        OPTION* pOp;
        OP_IPV4_6* pIp;
        ADDR_INFO* pAddr;

        /*
         * when using com via RM, provide to the requesting service application
         * the OFFERed service with the IP option of the client endpoint created in
         * RM, instead of the IP option of the service provider.
         *
         */

        pOp = (OPTION*)pPos; /* use only length and type */
        pPos += SOMEIP_SD_OPTION_FORMAT_SIZE;
        pIp = (OP_IPV4_6*)pPos;
        pPos += sizeof(OP_IPV4_6);

        pAddr = &pSnReq->pSn->pEpn->lAddr;

        if (AF_INET == pAddr->family) {
            pOp->type = SD_OP_IP4_ENDPOINT;
            pOp->length = SOMEIP_SD_OP_IPv4_LEN;
            pIp->type = SD_OP_IP4_ENDPOINT;
            pIp->addr4_6.v4 = ((struct sockaddr_in*)&pAddr->addr)->sin_addr;
        } else if (AF_INET6 == pAddr->family) {
            pOp->type = SD_OP_IP6_ENDPOINT;
            pOp->length = SOMEIP_SD_OP_IPv6_LEN;
            pIp->type = SD_OP_IP6_ENDPOINT;
            pIp->addr4_6.v6 = ((struct sockaddr_in6*)&pAddr->addr)->sin6_addr;
        }
        pIp->proto = (SD_OPTION_PROTO)pAddr->protocol;
        pIp->port = pSnReq->pSn->pEpn->port;
    }
#else
    OPTION_NODE* pOpNode = NULL;
    SLIST_FOREACH(pOpNode, &pSnOff->sdOptLst, node)
    {
        if ((pOpNode->pOption->type == SD_OP_IP4_ENDPOINT) || (pOpNode->pOption->type == SD_OP_IP6_ENDPOINT)) {
            (void)memcpy(pPos, pOpNode->pOption, SOMEIP_SD_OPTION_FORMAT_SIZE);
            pPos += SOMEIP_SD_OPTION_FORMAT_SIZE;
            (void)memcpy(pPos, pOpNode->pOption->pSpec, sizeof(OP_IPV4_6));
            pPos += sizeof(OP_IPV4_6);
            break;
        }
    }
#endif

    STATUS rc = routerManagerSendProxy(pRm, pBuf, (uint32_t)(pPos - pBuf), pSnReq->c);

    free(pBuf);
    return rc;
}

/*******************************************************************************
 *
 * routerManagerCheckRequesters - check requesters list for this OFFER
 *
 * Parse the list of requested services and response with an OFFER to each
 * request matching with the offered service.
 *
 * RETURNS: number of responded OFFERs
 */

LOCAL uint32_t routerManagerCheckRequesters(ROUTER_MANAGER* pRm, serviceNode* pSnOff)
{
    serviceNode* pSnReq = NULL;
    uint32_t resp; /* number of responses */

    resp = 0;

    /*
     * Sync access to req list because it's also write from local
     * EP callback (when local requests are received)
     */

    pthread_mutex_lock(&pRm->reqServMutex);
    SLIST_FOREACH(pSnReq, pRm->pReqServ, node)
    {
        if ((pSnReq->s.service == pSnOff->s.service)
            && ((pSnReq->s.instance == SOMEIP_ANY_INSTANCE) || (pSnReq->s.instance == pSnOff->s.instance))
            && ((pSnReq->s.majVer == SOMEIP_ANY_MAJOR) || (pSnReq->s.majVer == pSnOff->s.majVer))
            && ((pSnReq->s.minVer == SOMEIP_ANY_MINOR) || (pSnReq->s.minVer == pSnOff->s.minVer))) {
#ifdef SOMEIP_COM_RM
            STATUS rc;
            rc = routerManagerClntEpAttach(pRm, pSnReq->pSn, pSnOff);
            if (OK != rc) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR,
                    "SOME/IP-RM Could not attach client endpoint for "
                    "Service [0x%04X:0x%04X] for client [%d]",
                    pSnReq->s.service,
                    pSnReq->s.instance,
                    pSnReq->c);
            }
#endif

            /* stop sending FIND entries if the request has a response */

            if (!pSnReq->isMainPhase) {
                servDiscServiceStopRequest(pRm->pSd, pSnReq->s.service, pSnReq->s.instance);
            }

            if (routerManagerOfferToRequester(pRm, pSnOff, pSnReq) == OK) {
                resp++;
            }
        }
    }
    pthread_mutex_unlock(&pRm->reqServMutex);
    return resp;
}

/*******************************************************************************
 *
 * routerManagerCheckOffers - check offers list for this FIND
 *
 * Parse the list of offered services and response with an OFFER for each entry
 * matching the requested entry.
 *
 * RETURNS: number of responded OFFERs
 */

LOCAL uint32_t routerManagerCheckOffers(ROUTER_MANAGER* pRm, serviceNode* pSnReq)
{
    serviceNode* pSnOff = NULL;
    uint32_t resp; /* number of responses */

    resp = 0;

    /*
     * Sync access to offers list because it's also write from RM udp EP
     * callback or from local EP (when offers are received)
     */

    pthread_mutex_lock(&pRm->offServMutex);
    SLIST_FOREACH(pSnOff, pRm->pOffServ, node)
    {
        if ((pSnReq->s.service == pSnOff->s.service)
            && ((pSnReq->s.instance == SOMEIP_ANY_INSTANCE) || (pSnReq->s.instance == pSnOff->s.instance))
            && ((pSnReq->s.majVer == SOMEIP_ANY_MAJOR) || (pSnReq->s.majVer == pSnOff->s.majVer))
            && ((pSnReq->s.minVer == SOMEIP_ANY_MINOR) || (pSnReq->s.minVer == pSnOff->s.minVer))) {
            if (routerManagerOfferToRequester(pRm, pSnOff, pSnReq) == OK) {
                resp++;
            }
        }
    }
    pthread_mutex_unlock(&pRm->offServMutex);
    return resp;
}

/*******************************************************************************
 *
 * routerManagerNewSdEp - new service discovery endpoint
 *
 * Alloc and initialize SOME/IP-SD endpoint.
 *
 * RETURNS: OK if endpoint successfully created, ERROR if can not get address
 * info
 */

LOCAL UDP_SRV_EPOINT* routerManagerNewSdEp(ROUTER_MANAGER* pRm, BOOL bMast)
{
    UDP_SRV_EPOINT* pSdSrvEp;

    /* server endpoint for SOME/IP-SD */

    pSdSrvEp = udpServerEndpointNew();
    if (pSdSrvEp == NULL) {
        return NULL;
    }
    pSdSrvEp->mcast = bMast;
    pSdSrvEp->lPort = pRm->pSvc->cfg.sdPort;
    pSdSrvEp->toPort = pRm->pSvc->cfg.sdPort;
    pSdSrvEp->pRcvCbk = routerManagerUdpRcvCbk;
    pSdSrvEp->pItsApp = (void*)pRm;
    pSdSrvEp->pUnicast = pRm->pSvc->cfg.pUnicast;
    pSdSrvEp->pMulticast = pRm->pSvc->cfg.pSdMcast;

    return pSdSrvEp;
}

/*******************************************************************************
 *
 * routerManagerSubFindByEP - find subscription by endpoint
 *
 * Find subscription on the specified service, based on event group and
 * subscription client information (address, proto, port).
 * *
 * RETURNS:
 * - subscription node if found
 * - NULL if not found
 */

LOCAL RM_SUBS_NODE* routerManagerSubFindByEP(serviceNode* pSn, EVGR_ENTRY* pEe, OPT_LST* pOptLst)
{
    RM_SUBS_NODE* pSubN = NULL;
    OP_IPV4_6* pOpIp;
    OP_IPV4_6* pSOpIp;

    pSOpIp = (OP_IPV4_6*)(SLIST_FIRST(pOptLst))->pOption->pSpec;

    SLIST_FOREACH(pSubN, &pSn->subsLst, node)
    {
        pOpIp = &pSubN->info.clnt.ipOp;

        if ((pSubN->info.evgr.evgr == pEe->evgr) && (pOpIp->port == pSOpIp->port) && (pOpIp->proto == pSOpIp->proto)
            && (((pOpIp->type == SD_OP_IP4_ENDPOINT) && (pOpIp->addr4_6.v4.s_addr == pSOpIp->addr4_6.v4.s_addr))
                || ((pOpIp->type == SD_OP_IP6_ENDPOINT)
                    && (memcmp(&pOpIp->addr4_6.v6, &pSOpIp->addr4_6.v6, sizeof(struct in6_addr)) == 0)))) {
            return pSubN;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * routerManagerSubFindByCnt - find subscription by counter
 *
 * Find subscription on the specified service, based on event group and
 * subscription client information (subscription counter).
 * *
 * RETURNS:
 * - subscription node if found
 * - NULL if not found
 */

LOCAL RM_SUBS_NODE* routerManagerSubFindByCnt(serviceNode* pSn, EVGR_ENTRY* pEe)
{
    RM_SUBS_NODE* pSubN = NULL;

    SLIST_FOREACH(pSubN, &pSn->subsLst, node)
    {
        if ((pSubN->info.evgr.evgr == pEe->evgr) && (pSubN->info.clnt.cnt == pEe->cnt)) {
            return pSubN;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * routerManagerSubFind - find subscription
 *
 * Find subscription on the specified service, based on event group and
 * subscription client information.
 * *
 * RETURNS:
 * - subscription node if found
 * - NULL if not found
 */

LOCAL RM_SUBS_NODE* routerManagerSubFind(serviceNode* pSn, EVGR_ENTRY* pEe, OPT_LST* pOptLst)
{
    if (SUBSCRIBE_EVENTGROUP == pEe->type) {
        return routerManagerSubFindByEP(pSn, pEe, pOptLst);
    } else if (SUBSCRIBE_EVENTGROUP_ACK == pEe->type) {
        return routerManagerSubFindByCnt(pSn, pEe);
    }
    return NULL;
}

/*******************************************************************************
 *
 * routerManagerSubAdd - add new subscription
 *
 * Create a subscription node and added in the list of subscription for the
 * specified service, based on event group and subscription client information
 * (address, protocol, port).
 *
 * RETURNS:
 * - subscription node if successfully created
 * - NULL if can not create subscription
 */

LOCAL RM_SUBS_NODE* routerManagerSubAdd(serviceNode* pSn, EVGR_ENTRY* pEe, CLIENT clnt, OPT_LST* pOptLst)
{
    RM_SUBS_NODE* pSubN;
    RM_SUBS_NODE* pSubNTmp;
    OP_IPV4_6* pOpIp;

    pSubN = malloc(sizeof(RM_SUBS_NODE));
    if (NULL == pSubN) {
        return NULL;
    }
    pOpIp = (OP_IPV4_6*)(SLIST_FIRST(pOptLst))->pOption->pSpec;

    SLIST_NEXT(pSubN, node) = NULL;
    pSubN->info.evgr.evgr = pEe->evgr;
    pSubN->info.evgr.state = SUBS_STATE_IN_PROG;
    pSubN->info.clnt.clnt = clnt;
    pSubN->info.clnt.ipOp = *pOpIp;

    SLIST_INSERT_TAIL(&pSn->subsLst, pSubNTmp, pSubN, node);
    pSn->noSubPend++;

    return pSubN;
}

/*******************************************************************************
 *
 * routerManagerSubRem - remove subscription
 *
 * Remove the subscription from the list regardless its subscription state.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerSubRem(serviceNode* pSn, RM_SUBS_NODE* pSubN)
{
    SLIST_REMOVE(&pSn->subsLst, pSubN, rmSubsNode, node);
    free(pSubN);
}

/*******************************************************************************
 *
 * routerManagerSubToLocal - subscribe to local
 *
 * This function is used to send subscription to local application that is
 * offering the service. Just build the message based on the supplied
 * subscription information (event group entry + endpoint) and send it to the
 * local application.
 *
 * RETURNS: OK if message sent, ERROR if can not allocate message or can not send
 * to local application.
 */

LOCAL STATUS routerManagerSubToLocal(ROUTER_MANAGER* pRm, EVGR_ENTRY* pEe, OPT_LST* pOptLst, CLIENT src, CLIENT dest)
{
    const uint32_t sz = SOMEIP_MAX_LOC_MSG_SIZE;
    uint8_t* pBuf = calloc(sz, sizeof(uint8_t));
    if (NULL == pBuf) {
        return ERROR;
    }

    uint8_t* pPos = pBuf; /* fill in data to be sent: control + header + data */

    SOMEIP_HEADER* pHdr = (SOMEIP_HEADER*)pPos;
    pPos += sizeof(SOMEIP_HEADER);
    pHdr->service = SOMEIP_SD_SERVICE;
    pHdr->method = SOMEIP_SD_METHOD;
    pHdr->length = SOMEIP_RES_LEN_MAX;
    pHdr->client = src;
    pHdr->session = SOMEIP_SESSION_ID_INIT;
    pHdr->protVer = SOMEIP_PROTOCOL_VERSION;
    pHdr->ifaceVer = SOMEIP_INTERFACE_VERSION;
    pHdr->msgType = E_NOTIFICATION;
    pHdr->retCode = E_OK;

    (void)memcpy(pPos, pEe, sizeof(EVGR_ENTRY));
    pPos += sizeof(EVGR_ENTRY);

    OPTION_NODE* pOpNode = NULL;
    SLIST_FOREACH(pOpNode, pOptLst, node)
    {
        if ((pOpNode->pOption->type == SD_OP_IP4_ENDPOINT) || (pOpNode->pOption->type == SD_OP_IP6_ENDPOINT)
            || (pOpNode->pOption->type == SD_OP_LOCAL)) {
            (void)memcpy(pPos, pOpNode->pOption, SOMEIP_SD_OPTION_FORMAT_SIZE);
            pPos += SOMEIP_SD_OPTION_FORMAT_SIZE;
            (void)memcpy(pPos, pOpNode->pOption->pSpec, sizeof(OP_IPV4_6));
            pPos += sizeof(OP_IPV4_6);
            break;
        }
    }

    STATUS rc = routerManagerSendProxy(pRm, pBuf, (uint32_t)(pPos - pBuf), dest);

    free(pBuf);
    return rc;
}

/*******************************************************************************
 *
 * routerManagerSubForward - forward subscription to offering service
 *
 * This routine is used to send subscription to the offering service.
 * - for local offered services send the subscription to local offering app
 * - for remote services use service discovery
 *
 * RETURNS: STATUS
 */

LOCAL STATUS routerManagerSubForward(ROUTER_MANAGER* pRm,
    EVGR_ENTRY* pEe,
    OPT_LST* pOptLst,
    CLIENT src,
    CLIENT dest,
    serviceNode* pSnOff)
{
    STATUS rc = OK;

    if (dest != SOMEIP_CLIENT_INVALID) /* locally offered service */
    {
        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "Forward subscribe to client "
            "[0x%04X]",
            dest);
        rc = routerManagerSubToLocal(pRm, pEe, pOptLst, src, dest);
    } else /* remote offered service */
    {
        rc = servDiscEvgrSubscribe(pRm->pSd, pEe, pOptLst, pSnOff);
    }

    return rc;
}

/*******************************************************************************
 *
 * routerManagerProcEvgrSub - process local and remote subscribe event group
 *
 * This routine is used to process the event group for local and remote
 * subscriptions.
 * Local issued subscriptions are allowed for both local and remote service.
 * Remote subscriptions are allowed only for local offered services.
 *
 * RETURNS: subscription state:
 * - SUBS_STATE_ACK - already acked in router manager
 * - SUBS_STATE_NOT_ACK - can not ack subscription (e.g. subscriptions limit)
 * - SUBS_STATE_IN_PROG - subscription sent to the offering application (response
 * is expected)
 */

LOCAL SUBS_STATE routerManagerProcEvgrSub(ROUTER_MANAGER* pRm, EVGR_ENTRY* pEe, OPT_LST* pOptLst, CLIENT clnt)
{
    SUBS_STATE subState = SUBS_STATE_NACK;
    CLIENT dest;
    serviceNode* pSnOff;
    SERV_ENTRY se;
    RM_SUBS_NODE* pSubN;

    /* get the requested service entry and the offered service entry */

    (void)memset(&se, 0, sizeof(SERV_ENTRY));
    se.service = pEe->service;
    se.instance = pEe->instance;

    /* remote subscription only on local offered services */

    pSnOff = serviceListFindServiceInstance(pRm->pOffServ, &se, 0);
    if ((NULL == pSnOff)
        || ((SUBSCRIBE_EVENTGROUP == pEe->type) && (SOMEIP_CLIENT_INVALID == clnt)
            && (SOMEIP_CLIENT_INVALID == pSnOff->c))) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Service to subscribe to not offered [0x%04X:0x%04X:"
            "0x%04X]",
            pEe->service,
            pEe->instance,
            pEe->evgr);
        return SUBS_STATE_NACK;
    }

    subState = SUBS_STATE_NACK;

    pSubN = routerManagerSubFind(pSnOff, pEe, pOptLst);
    if (SD_EN_SUB_EVGRP == pEe->type) {
        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "Subscribe to [0x%04X:0x%04X:0x%04X] "
            "client [0x%04X]",
            pSnOff->s.service,
            pSnOff->s.instance,
            pEe->evgr,
            pSnOff->c);

        dest = pSnOff->c;
        if (SOMEIP_SD_TTL_EXP != pEe->ttl) /* subscribe */
        {
            if (NULL != pSubN) {
                SOMEIP_DBG(SOMEIP_DBG_RX,
                    "Subscribe already issued "
                    "[0x%04X:0x%04X:0x%04X]",
                    pEe->service,
                    pEe->instance,
                    pEe->evgr);
            } else {
                pSubN = routerManagerSubAdd(pSnOff, pEe, clnt, pOptLst);
                if (NULL == pSubN) /* subscription not added -> NACK */
                {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Can not create subscription node "
                        "[0x%04X:0x%04X:0x%04X]",
                        pEe->service,
                        pEe->instance,
                        pEe->evgr);
                    return SUBS_STATE_NACK;
                }
                routerManagerSubForward(pRm, pEe, pOptLst, clnt, dest, pSnOff);
            }
            return pSubN->info.evgr.state;
        } else /* stop subscribe */
        {
            if (NULL == pSubN) {
                SOMEIP_DBG(SOMEIP_DBG_MSG,
                    "Subscription not existing "
                    "[0x%04X:0x%04X:0x%04X]",
                    pEe->service,
                    pEe->instance);
                return SUBS_STATE_NEXIST;
            } else {
                pSubN->info.evgr.state = SUBS_STATE_NACK;
                routerManagerSubForward(pRm, pEe, pOptLst, clnt, dest, pSnOff);
                routerManagerSubRem(pSnOff, pSubN);
                return SUBS_STATE_REMOVED;
            }
        }
    } else if (SD_EN_SUB_EVGRP_ACK == pEe->type) {
        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "Subscribe ACK for "
            "[0x%04X:0x%04X:0x%04X] client [0x%04X]",
            pSnOff->s.service,
            pSnOff->s.instance,
            pEe->evgr,
            pSnOff->c);

        if (NULL == pSubN) {
            SOMEIP_DBG(SOMEIP_DBG_RX,
                "No subscription found this client on "
                "[0x%04X:0x%04X:0x%04X]",
                pEe->service,
                pEe->instance,
                pEe->evgr);
            return SUBS_STATE_NEXIST;
        }

        dest = pSubN->info.clnt.clnt;
        if (SOMEIP_SD_TTL_EXP != pEe->ttl) /* subscribe ack */
        {
            pSubN->info.evgr.state = SUBS_STATE_ACK;
            routerManagerSubForward(pRm, pEe, pOptLst, clnt, dest, pSnOff);

#if SOMEIP_USE_RM_COM
            if (OK != routerManagerRegSubClient(pRm, pEe, pOptLst, pSubN)) {
                return SUBS_STATE_NACK;
            }
#endif
        } else /* subscribe nack */
        {
            pSubN->info.evgr.state = SUBS_STATE_NACK;
            routerManagerSubForward(pRm, pEe, pOptLst, clnt, dest, pSnOff);
            routerManagerSubRem(pSnOff, pSubN);
            return SUBS_STATE_REMOVED;
        }
    }

    return subState;
}

/*******************************************************************************
 *
 * routerManagerSdProcEvgrSub - process remote subscribe event group entry
 *
 * This routine is used to process the offer entry received from remote nodes via
 * service discovery.
 *
 * RETURNS: subscription status
 */

SUBS_STATE routerManagerSdProcEvgrSub(ROUTER_MANAGER* pRm, EVGR_ENTRY* pEe, OPT_LST* pOptLst)
{
    OPT_LST* pOptLstSave;
    SUBS_STATE retVal = SUBS_STATE_NA;

    pOptLstSave = serviceListDuplicateOptionsList(pOptLst);

    if (NULL != pOptLstSave) {
        retVal = routerManagerProcEvgrSub(pRm, pEe, pOptLstSave, 0);
        free(pOptLstSave);
    }
    return retVal;
}

/*******************************************************************************
 *
 * routerManagerClrOpLst - clear the option list entries
 *
 * This routine is used to remove list entries and free the allocated memory.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerClrOpLst(OPT_LST* pOptLst)
{
    OPTION_NODE* pOpn;

    while (!SLIST_EMPTY(pOptLst)) {
        pOpn = SLIST_FIRST(pOptLst);
        SLIST_REMOVE_HEAD(pOptLst, node);
        free(pOpn->pOption->pSpec);
        free(pOpn->pOption);
        free(pOpn);
    }
}

/*******************************************************************************
 *
 * routerMaganerProcClnt - process client service applications
 *
 * This function is used for maintenance of the communication with client
 * service applications: create communication channel if not existing yet.
 *
 * RETURNS: STATUS
 * OK - Communication channel to the client is fine
 * ERROR - errors occurred while handling communication channel
 */

LOCAL STATUS routerMaganerProcClnt(ROUTER_MANAGER* pRm, CLIENT clnt)
{
#ifdef SOMEIP_USE_LCL_SRV_EP_TO_RESP
    /* no need to handle client endpoint, server endpoint is used for send */
    (void)(pRm);
    (void)(clnt);
#else

    if (pRm->pLclClntEp[clnt] == NULL) {
        LCL_CLNT_EPOINT* pLclEp;

        /* register the new client to the daemon and create a local end point */

        pLclEp = localClientEndpointNew();
        if (pLclEp == NULL) {
            SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
                "Can not alloc endpoint to "
                "client [0x%04X]",
                clnt);
            return ERROR;
        }
        pLclEp->id = clnt;
        if (localClientEndpointCreate(pLclEp) != OK) {
            localClientEndpointDelete(pLclEp);
            SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
                "Can not create endpoint to "
                "client [0x%04X]",
                clnt);
            return ERROR;
        }

        pRm->pLclClntEp[clnt] = pLclEp;

        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "New client with ID=[0x%04X] is "
            "registered to the daemon",
            clnt);
    }
#endif /* SOMEIP_USE_LCL_SRV_EP_TO_RESP */
    return OK;
}

/*******************************************************************************
 *
 * routerManagerProcServDisc - process SOME/IP-SD messages
 *
 * This function is used to process SOME/IP-SD messages.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerProcServDisc(ROUTER_MANAGER* pRm, uint8_t* pData, uint32_t len)
{
    SOMEIP_HEADER* pHdr;
    uint8_t* pPos;
    SERV_ENTRY* pSe;
    OPT_LST optLst;
    uint32_t remain;

    pPos = pData;

    pHdr = (SOMEIP_HEADER*)pPos;
    pPos += sizeof(SOMEIP_HEADER);

    /*
     * temporary handling of only 1 service entry followed by 1 service
     * option
     */

    if ((len - (pPos - pData)) < (int32_t)sizeof(SERV_ENTRY)) {
        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM, "SOME/IP-RM: rx to short data");
        return;
    }

    pSe = (SERV_ENTRY*)pPos;

    if ((pSe->type == SD_EN_FIND_SERV) || (pSe->type == SD_EN_OFFER_SERV)) {
        /* process the new service discovery message */

        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "SOME/IP-RM: Received local SD service entry "
            "[0x%02X:0x%04X:0x%04X]",
            pSe->type,
            pSe->service,
            pSe->instance);

        pPos += sizeof(SERV_ENTRY);
        remain = (uint32_t)(len - (pPos - pData));
        if (OK != routerManagerCreateOptionsList(pPos, pSe->noOp1, &optLst, remain)) {
            return;
        }
        routerManagerProcServEntry(pRm, pSe, &optLst, pHdr->client);
    } else if ((pSe->type == SD_EN_SUB_EVGRP) || (pSe->type == SD_EN_SUB_EVGRP_ACK)) {
        /* process the new service discovery event message */

        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
            "SOME/IP-RM: Received local SD event group entry "
            "[0x%02X:0x%04X:0x%04X]",
            pSe->type,
            pSe->service,
            pSe->instance);

        if ((uint32_t)(pPos - pData) < len) {
            remain = (uint32_t)(len - (pPos - pData));
        } else {
            SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM, "SOME/IP-RM: No SD event group data!");
            return;
        }
        routerManagerProcEvgEntry(pRm, pHdr, pPos, remain);
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-RM: Received local unknown SD message, "
            "discard");
    }
}

/*******************************************************************************
 *
 * routerManagerSendProxy - proxy send message
 *
 * Use this function to forward the message to the specified local client.
 *
 * RETURNS: STATUS:
 * - OK - message successfully sent
 * - ERROR reported by the endpoint send function
 */

LOCAL STATUS routerManagerSendProxy(ROUTER_MANAGER* pRm, uint8_t* pBuf, uint32_t len, CLIENT dest)
{
    STATUS rc;

#ifdef SOMEIP_USE_LCL_SRV_EP_TO_RESP
    SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM,
        "sending data to local client with "
        "ID=[0x%04X]",
        dest);
    pRm->pLclSrvEp->destId = dest;
    rc = localServerEndpointSend(pRm->pLclSrvEp, pBuf, len);
#else
    if (NULL != pRm->pLclClntEp[dest]) {
        rc = localClientEndpointSend(pRm->pLclClntEp[dest], pBuf, len);
    } else {
        rc = ERROR;
    }
#endif
    return rc;
}

/*******************************************************************************
 *
 * routerManagerResubscribe - resubscribe remote event groups
 *
 * Use this function to forward the message to the specified local client.
 *
 * RETURNS: STATUS:
 * - OK - message successfully sent
 * - ERROR reported by the endpoint send function
 */

LOCAL STATUS routerManagerResubRmt(ROUTER_MANAGER* pRm, serviceNode* pSn)
{
    RM_SUBS_NODE* pSubN = NULL;
    OPT_LST optLst;
    OPTION_NODE opN;
    OPTION option;
    OP_IPV4_6 ipOp;
    EVGR_ENTRY ee;
    STATUS rc;

    memset(&ee, 0, sizeof(EVGR_ENTRY));
    ee.service = pSn->s.service;
    ee.instance = pSn->s.instance;
    ee.majVer = pSn->s.majVer;
    ee.ttl = SOMEIP_SD_DEFAULT_TTL;
    ee.type = SD_EN_SUB_EVGRP;

    SLIST_INIT(&optLst);
    SLIST_NEXT(&opN, node) = NULL;
    option.pSpec = &ipOp;
    opN.pOption = &option;
    SLIST_INSERT_HEAD(&optLst, &opN, node);
    SLIST_FOREACH(pSubN, &pSn->subsLst, node)
    {
        if (pSubN->info.evgr.state == SUBS_STATE_ACK) {
            option.type = pSubN->info.clnt.ipOp.type;
            if ((SD_OP_IP4_ENDPOINT == option.type) || (SD_OP_IP4_MULTICAST == option.type)) {
                option.length = SOMEIP_SD_OP_IPv4_LEN;
            } else {
                option.length = SOMEIP_SD_OP_IPv6_LEN;
            }
            ee.noOp1++;
            ee.evgr = pSubN->info.evgr.evgr;
            ipOp = pSubN->info.clnt.ipOp;

            rc = routerManagerSubForward(pRm, &ee, &optLst, pSubN->info.clnt.clnt, 0, pSn);
            if (OK != rc) {
                return rc;
            }
        }
    }

    return OK;
}

#if SOMEIP_USE_RM_COM /* communication via Router Manager */

/*******************************************************************************
 *
 * routerManagerOfferServ - offer service to other communicating partners
 *
 * This routine is used to create service node that offers a service instance,
 * having attached a server endpoint based on the configuration, where it is
 * listening for requests.
 *
 * RETURNS:
 * - pointer to the new created service node or the existing node in the list if
 * it already exists
 * - NULL - can not create a new service node (memory allocation, missing
 * configuration or could not attach server endpoint
 */

LOCAL SRVC_NODE* routerManagerOfferServ(ROUTER_MANAGER* pRm,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer,
    CLIENT clnt)
{
    STATUS rc;
    SRVC_NODE* pSn;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-RM [0x%04X] offer service "
        "[0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_OFFER);
    if (pSn != NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] already registered!", serv, inst);
        return pSn;
    }

    pSn = svcServNodeCreate(pRm->pSvc, serv, inst, majVer, minVer);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] node create error!", serv, inst);
        return NULL;
    }

    pSn->srvType = SRV_OFFER;
    pSn->clntId = clnt;

    if (NULL == pSn->pCfg) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] missing configuration for OFFER", serv, inst);
        svcServNodeRemove(pSn);
        return NULL;
    }

    rc = svcServNodeSrvEpAttach(pSn);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] can not attach server endpoint", serv, inst);
        svcServNodeDelete(pSn);
        return NULL;
    }

    return pSn;
}

/*******************************************************************************
 *
 * routerManagerStopOfferServ - stop offering service instances
 *
 * This routine is used to stop offering a service.
 * - close listening endpoints
 * RETURNS: STATUS
 * - ERROR -cannot stop offering service message
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerStopOfferServ(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst)
{
    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-RM [0x%04X] stop offer service "
        "[0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        serv,
        inst);

    SRVC_NODE* pSn = svcFindService(pRm->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not present");
        return ERROR;
    }

    svcServNodeDelete(pSn);

    return OK;
}

/*******************************************************************************
 *
 * routerManagerClntEpAttach - attach client endpoint
 *
 * This routine is used to attach client endpoint to the server. Offering service
 * can be provided as parameter or it can be searched for.
 *
 * RETURNS: STATUS
 * - OK - service not available yet, enpoint create successfully or existing
 * - ERROR - could not create endpoint due to missing service or information
 */

LOCAL STATUS routerManagerClntEpAttach(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, serviceNode* pSnOff)
{
    SERV_ENTRY se;
    OPTION_NODE* pOpNode = NULL;
    ADDR_INFO addr;
    ENDP_TYPE epType = ENDP_LOCAL;
    STATUS rc;
    CLIENT clnt;
    OP_IPV4_6* pIpOp;

    se.service = pSn->serv;
    se.instance = pSn->inst;
    se.type = SD_EN_OFFER_SERV;

    pthread_mutex_lock(&pRm->offServMutex);
    if (NULL == pSnOff) {
        pSnOff = serviceListFindServiceInstance(pRm->pOffServ, &se, 0);
    }

    if (NULL == pSnOff) /* service not offered */
    {
        pthread_mutex_unlock(&pRm->offServMutex);
        return OK;
    }

    /* service available attach client endpoint */

    SLIST_FOREACH(pOpNode, &pSnOff->sdOptLst, node)
    {
        if ((pOpNode->pOption->type == SD_OP_IP4_ENDPOINT) || (pOpNode->pOption->type == SD_OP_IP6_ENDPOINT)) {
            break;
        }
    }

    if (NULL == pOpNode) {
        pthread_mutex_unlock(&pRm->offServMutex);
        return ERROR;
    }

    pIpOp = pOpNode->pOption->pSpec;

    rc = svcSdGetEpAddr(pRm->pSvc, pIpOp, &addr, &epType);
    if (rc != OK) {
        pthread_mutex_unlock(&pRm->offServMutex);
        return rc;
    }

    clnt = pSnOff->c;
    pthread_mutex_unlock(&pRm->offServMutex);

    pSn->avail = TRUE;
    rc = svcServNodeClntEpAttach(pSn, &addr, clnt, epType);

    return rc;
}

/*******************************************************************************
 *
 * routerManagerRequestServ - request service instances
 *
 * This routine is used for requesting a service instances.
 *
 * RETURNS:
 * - pointer to the created service node if created successfully
 * - NULL - service node can not be created
 */

LOCAL SRVC_NODE* routerManagerRequestServ(ROUTER_MANAGER* pRm,
    SERVICE serv,
    INSTANCE inst,
    MAJOR_VERSION majVer,
    MINOR_VERSION minVer,
    CLIENT clnt)
{
    SRVC_NODE* pSn;
    STATUS rc;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-RM [0x%04X] request service "
        "[0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_FIND);
    if (NULL != pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service already present!");
        return pSn;
    }

    pSn = svcServNodeCreate(pRm->pSvc, serv, inst, majVer, minVer);
    if (NULL == pSn) {
        return NULL;
    }
    pSn->srvType = SRV_FIND;
    pSn->clntId = clnt;

    /* check if service is available local or remote */

    rc = routerManagerClntEpAttach(pRm, pSn, NULL);
    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-RM Could not attach client endpoint for Service "
            "[0x%04X:0x%04X]",
            serv,
            inst);
        svcServNodeRemove(pSn);
        pSn = NULL;
    }

    return pSn;
}

/*******************************************************************************
 *
 * routerManagerReleaseServ - release service instances
 *
 * This routine is used for releasing service previously requested.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create find service message
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerReleaseServ(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst)
{
    SRVC_NODE* pSn;

    SOMEIP_DBG(SOMEIP_DBG_SERV,
        "SOME/IP-RM [0x%04X] release service "
        "[0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not present");
        return ERROR;
    }

    svcServNodeRemove(pSn);

    return OK;
}

/*******************************************************************************
 *
 * routerManagerServAddIpOp - add the IP option to the option list
 *
 * This routine is used add to the supplied option list the IP option associated
 * to the service node endpoint
 * RETURNS: STATUS
 * - ERROR - can not add option node (memory allocation error)
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerServAddIpOp(SRVC_NODE* pSn, OPT_LST* pOptLst)
{
    OPTION* pOp;
    OP_IPV4_6* pIpOp;
    OPTION_NODE* pOpn;
    ENDP_NODE* pEpn;
    ADDR_INFO* pAddr;
    SD_OPTION_PROTO proto;

    pOp = calloc(1, sizeof(OPTION));
    if (NULL == pOp) {
        return ERROR;
    }
    pIpOp = calloc(1, sizeof(OP_IPV4_6));
    if (NULL == pIpOp) {
        free(pOp);
        return ERROR;
    }
    pOpn = calloc(1, sizeof(OPTION_NODE));
    if (NULL == pOpn) {
        free(pOp);
        free(pIpOp);
        return ERROR;
    }

    pEpn = pSn->pEpn;
    pAddr = &pEpn->lAddr;
    if (ENDP_UDP == pSn->pEpn->type) {
        proto = SD_L4PROTO_UDP;
    } else if (ENDP_TCP == pSn->pEpn->type) {
        proto = SD_L4PROTO_TCP;
    } else {
        proto = SD_L4PROTO_LOCAL;
    }

    if (AF_INET == pAddr->family) {
        pOp->type = SD_OP_IP4_ENDPOINT;
        pOp->length = SOMEIP_SD_OP_IPv4_LEN;
        pIpOp->type = SD_OP_IP4_ENDPOINT;
        pIpOp->addr4_6.v4 = ((struct sockaddr_in*)&pAddr->addr)->sin_addr;
    } else if (AF_INET6 == pAddr->family) {
        pOp->type = SD_OP_IP6_ENDPOINT;
        pOp->length = SOMEIP_SD_OP_IPv6_LEN;
        pIpOp->type = SD_OP_IP6_ENDPOINT;
        pIpOp->addr4_6.v6 = ((struct sockaddr_in6*)&pAddr->addr)->sin6_addr;
    }
    pIpOp->proto = proto;
    pIpOp->port = pEpn->port;
    pOp->pSpec = pIpOp;
    pOpn->pOption = pOp;
    SLIST_NEXT(pOpn, node) = NULL;

    SLIST_INSERT_HEAD(pOptLst, pOpn, node);

    return OK;
}

/*******************************************************************************
 *
 * routerManagerHndCbkMsg - handle on service message
 *
 * Handle the message received from the service handling.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerHndCbkMsg(SRVC_NODE* pSn, SOMEIP_MESSAGE* pMsg)
{
    ROUTER_MANAGER* pRm;
    BOOL isReq;
    SERVICE_TYPE srvType;
    char msgStr[SOMEIP_MSG_TYPE_NAME_SIZE];
    STATUS rc;

    pRm = (ROUTER_MANAGER*)pSn->pSvc->pParent;

    someipGetMsgTypeStr(pMsg->pHdr->msgType, msgStr);
    SOMEIP_DBG(SOMEIP_DBG_RECV,
        "SOME/IP-RM [0x%04X] received message [%s] "
        "on service [0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        msgStr,
        pMsg->pHdr->service,
        pMsg->pHdr->method,
        pMsg->pHdr->instance);

    isReq = SOMEIP_MSG_IS_REQ_ANY(pMsg);
    if (isReq) {
        srvType = SRV_OFFER;
    } else {
        srvType = SRV_FIND;
    }

    pSn = svcFindService(pRm->pSvc, pMsg->pHdr->service, pMsg->pHdr->instance, srvType);
    if (NULL == pSn) {
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] not available", pMsg->pHdr->service, pMsg->pHdr->instance);
        return;
    }

    if (OK != routerManagerMsgNtoH(pMsg)) {
        return;
    }

    rc = routerManagerSendProxy(pRm, pMsg->pLData, pMsg->len, pSn->clntId);
    if (OK != rc) {
        /* TODO: handle error handling, e.g. error counter */

        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM Could not proxy send.");
    }
}

/*******************************************************************************
 *
 * routerManagerCreateLclMsg - create SOMEIP message from the local buffer
 *
 * This function is create data structure for SOMEIP message based on the data
 * receive from local endpoint.
 *
 * RETURNS: N/A
 */

LOCAL SOMEIP_MESSAGE* routerManagerCreateLclMsg(uint8_t* pBuf, uint32_t len)
{
    uint8_t* pPos;
    SOMEIP_MESSAGE* pMsg;
    SOMEIP_PAYLOAD* pPld;
    SOMEIP_HEADER* pHdr;

    pPos = pBuf;
    pHdr = (SOMEIP_HEADER*)pPos;
    pMsg = someipCreateRecvMsg(pPos, len);
    if (pMsg == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not alloc memory for received message");
        return NULL;
    }
    pPld = someipPayloadNew(pPos + sizeof(SOMEIP_HEADER), len - sizeof(SOMEIP_HEADER));
    if (pPld == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not alloc memory for received message");
        someipMessageDelete(pMsg, RCV_MSG);
        return NULL;
    }
    pMsg->pPld = pPld;
    memcpy(pMsg->pHdr, pHdr, sizeof(SOMEIP_HEADER));

    return pMsg;
}

/*******************************************************************************
 *
 * routerManagerSend - service application send message
 *
 * This routine is used to send a message to pair service, either locally or over
 * the network.
 * For sending request with not response, set message type to E_REQUEST_NO_RETURN
 * in the message header.
 *
 * RETURNS: STATUS
 * - ERROR -cannot create a request message
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerSend(ROUTER_MANAGER* pRm, SOMEIP_MESSAGE* pMsg)
{
    SRVC_NODE* pSn = NULL;
    STATUS rc = OK;
    SERVICE_TYPE srvType;
    BOOL isReq;
    char msgStr[SOMEIP_MSG_TYPE_NAME_SIZE];

    someipGetMsgTypeStr(pMsg->pHdr->msgType, msgStr);
    SOMEIP_DBG(SOMEIP_DBG_SEND,
        "SOME/IP-RM [0x%04X] send message [%s] on "
        "service [0x%04X:0x%04X:0x%04X]",
        pMsg->pHdr->client,
        msgStr,
        pMsg->pHdr->service,
        pMsg->pHdr->method,
        pMsg->pHdr->instance);

    isReq = SOMEIP_MSG_IS_REQ_ANY(pMsg);
    if (isReq) {
        srvType = SRV_FIND;
    } else {
        srvType = SRV_OFFER;
    }

    pSn = svcFindService(pRm->pSvc, pMsg->pHdr->service, pMsg->pHdr->instance, srvType);
    if (NULL == pSn) {
        SOMEIP_LOG(
            SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] not available", pMsg->pHdr->service, pMsg->pHdr->instance);
        return ERROR;
    }

    if (isReq) {
        pMsg->pHdr->client = pSn->clntId;
        if (pRm->pSvc->bSesHnd) /* PRS_SOMEIP_00933 */
        {
            pMsg->pHdr->session = pSn->session;
        } else /* PRS_SOMEIP_00932 */
        {
            pMsg->pHdr->session = SOMEIP_SESSION_NA;
        }
    }

    if (NULL == pSn->pEpn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "No endpoint to send!");
        return ERROR;
    }

    if (SRV_FIND == pSn->srvType) {
        rc = routerManagerClntEpSend(pRm, pMsg, pSn);
    } else if (SRV_OFFER == pSn->srvType) {
        pMsg->pHdr->client = pMsg->pHdr->clientFrom;
        rc = routerManagerServEpSend(pRm, pMsg, pSn);
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service [0x%04X:0x%04X] type unknown", pMsg->pHdr->service, pMsg->pHdr->instance);
        return ERROR;
    }

    if (OK != rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not send.");
    } else {
        if (pRm->pSvc->bSesHnd) /* PRS_SOMEIP_00934 */
        {
            svcSessionTxInc(pSn);
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * routerManagerServEpSend - send on server enpoint
 *
 * This routine is used to send a message on a server endpoint.
 *
 * RETURNS: STATUS
 * ERROR - cannot alloc message buffer, unknown endpoint type or could not send
 * on endpoint
 * OK - operation succeeded
 */

LOCAL STATUS routerManagerServEpSend(ROUTER_MANAGER* pRm, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn)
{
    uint8_t* pBuf;
    STATUS rc = OK;
    SOMEIP_PAYLOAD* pPld;
    UDP_SRV_EPOINT* pUdpSEp;
    SRVC_NODE* pReqSn;
    BOOL bRc;

    pPld = pMsg->pPld;

    (void)pRm;

    pReqSn = svcFindReqServiceByClnt(pRm->pSvc, pMsg->pHdr->service, pMsg->pHdr->instance, pMsg->pHdr->client);
    if (NULL != pReqSn) /* service requested locally */
    {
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
        rc = routerManagerSendProxy(pRm, pBuf, sizeof(SOMEIP_HEADER) + (int)pPld->size, pMsg->pHdr->client);
        free(pBuf);
    } else /* remote client response */
    {
        REM_CLNT remClnt;

        if (OK != svcRemClntGet(pSn, pMsg->pHdr->client, &remClnt)) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Remote client not found");
            return ERROR;
        }

        if ((pPld->size > SOMEIP_HEADER_PAYLOAD_SIZE) && !pMsg->reliable) {
            if (SOMEIP_TP_EN) /* TP and UDP */
            {
                return svcTpTxStart(pRm->pSvc, pSn, pMsg);
            } else {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "Current payload max size set to: %d", SOMEIP_HEADER_PAYLOAD_SIZE);
                return ERROR;
            }
        }

        /* serialize message */

        pMsg->pHdr->length += pPld->size;
        bRc = someipMessageHeaderSerial(pMsg);
        bRc |= pMsg->pSer->pSerStr(pMsg->pSer, (uint8_t*)pPld->pData, (uint32_t)pPld->size);
        if (!bRc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM could not serialize message");
            return ERROR;
        }

        if (ENDP_UDP == pSn->pEpn->type) {
            pUdpSEp = (UDP_SRV_EPOINT*)pSn->pEpn->pEP;
            pUdpSEp->pToAddr = &remClnt.addr;
            pUdpSEp->toPort = remClnt.port;

            rc = udpServerEndpointSend(pUdpSEp, (void*)pMsg->pSer->pData, (int)pMsg->pSer->pos);
        } else if (ENDP_TCP == pSn->pEpn->type) {
            rc = tcpServerEndpointSend((TCP_SRV_EPOINT*)pSn->pEpn->pEP, (void*)pMsg->pSer->pData, (int)pMsg->pSer->pos);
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
 * routerManagerClntEpSend - send on client endpoint
 *
 * This routine is used to send a message on a client endpoint.
 *
 * RETURNS: STATUS
 * ERROR - cannot alloc message buffer, unknown endpoint type, or can not send on
 * endpoint
 * OK - operation succeeded
 */

LOCAL STATUS routerManagerClntEpSend(ROUTER_MANAGER* pRm, SOMEIP_MESSAGE* pMsg, SRVC_NODE* pSn)
{
    uint8_t* pBuf;
    STATUS rc;
    SOMEIP_PAYLOAD* pPld;
    LCL_CLNT_EPOINT* pLclCEp;

    pPld = pMsg->pPld;

    if (ENDP_LOCAL == pSn->pEpn->type) {
        pLclCEp = (LCL_CLNT_EPOINT*)pSn->pEpn->pEP;
        pMsg->pHdr->client = pSn->clntId;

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
                return svcTpTxStart(pRm->pSvc, pSn, pMsg);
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

/*******************************************************************************
 *
 * routerManagerProcMsg - process regular messages
 *
 * This function is used to process regular Request/Response SOME/IP messages.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerProcMsg(ROUTER_MANAGER* pRm, uint8_t* pBuf, uint32_t len)
{
    SOMEIP_MESSAGE* pMsg;
    STATUS rc;

    pMsg = routerManagerCreateLclMsg(pBuf, len);
    if (pMsg == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "SOME/IP-RM Can not create local message");
        return;
    }

    if (SOMEIP_MSG_IS_REQ_ANY(pMsg) || SOMEIP_MSG_IS_RESP(pMsg)) {
        rc = routerManagerSend(pRm, pMsg);
        if (OK != rc) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM Can not send method message");
            return;
        }
    }
}

/*******************************************************************************
 *
 * routerManagerMsgNtoH - network message to host buffer
 *
 * This function is used to create local message from network message.
 *
 * RETURNS: STATUS
 * - ERROR - if received message is to large to be processed locally, or can not
 * allocate memory for host format message
 * - OK - host format create successfully
 */

LOCAL STATUS routerManagerMsgNtoH(SOMEIP_MESSAGE* pMsg)
{
    uint8_t* pBuf;
    uint8_t* pPos;
    uint32_t len;

    len = SOMEIP_MAX_LOC_MSG_SIZE;
    if (len < (sizeof(SOMEIP_HEADER) + pMsg->pPld->size)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM Large network message");
        return ERROR;
    }
    pBuf = malloc(len);
    if (NULL == pBuf) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM Can not alloc local message");
        return ERROR;
    }

    pPos = pBuf;
    memcpy(pPos, pMsg->pHdr, sizeof(SOMEIP_HEADER));
    pPos += sizeof(SOMEIP_HEADER);

    memcpy(pPos, pMsg->pPld->pData, pMsg->pPld->size);
    pMsg->pLData = pBuf;
    pMsg->len = sizeof(SOMEIP_HEADER) + pMsg->pPld->size;

    return OK;
}

/*******************************************************************************
 *
 * routerManagerProcEvHnd - process SOME/IP-SD messages
 *
 * This function is used to process event related messages. It is used for both
 * event group subscription and event notifications.
 *
 * RETURNS: N/A
 */

LOCAL void routerManagerProcEvHnd(ROUTER_MANAGER* pRm, uint8_t* pData, uint32_t len)
{
    uint8_t* pPos;
    LCL_EV_HND* pEvHnd;

    pPos = pData;

    pPos += sizeof(SOMEIP_HEADER);

    /* after the header there should be 1 entry for event handling */

    if ((len - (pPos - pData)) < (int32_t)sizeof(LCL_EV_HND)) {
        SOMEIP_DBG(SOMEIP_DBG_LOCAL_COM, "SOME/IP-RM: rx to short data");
        return;
    }

    pEvHnd = (LCL_EV_HND*)pPos;
    pPos += sizeof(LCL_EV_HND);

    switch (pEvHnd->cmd) {
    case (LCL_CMD_OFFER_EV):
        routerManagerOfferEvent(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->ev, pEvHnd->evgr, pEvHnd->isField);
        break;
    case (LCL_CMD_STOP_OFFER_EV):
        routerManagerStopOfferEvent(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->ev, pEvHnd->evgr);
        break;
    case (LCL_CMD_REQUEST_EV):
        routerManagerRequestEvent(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->ev, pEvHnd->evgr, pEvHnd->isField);
        break;
    case (LCL_CMD_RELEASE_EV):
        routerManagerReleaseEvent(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->ev, pEvHnd->evgr);
        break;
    case (LCL_CMD_SUBSCRIBE_EV):
        routerManagerSubscribe(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->ev, 0, pEvHnd->evgr);
        break;
    case (LCL_CMD_UNSUBSCRIBE_EV):
        routerManagerUnsubscribe(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->evgr);
        break;
    case (LCL_CMD_SET_EVENT): {
        SOMEIP_PAYLOAD* pPld;

        pPld = someipPayloadNew(pPos, (uint32_t)(len - (pPos - pData)));
        if (NULL == pPld) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "SOME/IP-RM Can not create event payload!");
            return;
        }
        routerManagerNotify(pRm, pEvHnd->serv, pEvHnd->inst, pEvHnd->ev, pPld);
    } break;
    default:
        SOMEIP_LOG(SOMEIP_LOG_INFO, "SOME/IP-RM Unknown local command [%d]", pEvHnd->cmd);
        break;
    }
}

/*******************************************************************************
 *
 * routerManagerOfferEvent - offer event to other communicating partners
 *
 * This routine is used to enable event handling in the specified event group.
 *
 * RETURNS: STATUS
 * - ERROR - service not offered, cannot create event node, cannot create event
 * group node, cannot register event to event group
 * - OK - operation succeeded
 */

LOCAL STATUS
routerManagerOfferEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr, BOOL isField)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-RM [0x%04X] offer event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not offered");
        return ERROR;
    }

    /* check if event is already offered */

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        pEvN = svcCreateEvNode(pSn, ev, isField);
        if (NULL == pEvN) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offer event [%]", ev);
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

    return OK;
}

/*******************************************************************************
 *
 * routerManagerStopOfferEvent - stop offer event to other communicating partners
 *
 * This routine is used to disable event handling in the specified event group.
 *
 * RETURNS: STATUS
 * - ERROR - service not offered, event or event group not offered, cannot
 * unregister event/event group
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerStopOfferEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-RM [0x%04X] stop offer event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_OFFER);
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

    return OK;
}

/*******************************************************************************
 *
 * routerManagerRequestEvent - request event in event group
 *
 * This routine is used to request an event from the specified event group
 *
 * RETURNS: STATUS
 * - ERROR - service not requested, cannot create event/event group,
 * cannot register event to event group
 * - OK - operation succeeded
 */

LOCAL STATUS
routerManagerRequestEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr, BOOL isField)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-RM [0x%04X] request event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not requested");
        return ERROR;
    }

    /* check if event is already requested */

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        pEvN = svcCreateEvNode(pSn, ev, isField);
        if (NULL == pEvN) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create offer event [%]", ev);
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

LOCAL STATUS routerManagerReleaseEvent(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, EVGR evgr)
{
    SRVC_NODE* pSn;

    (void)ev;
    (void)evgr;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] release event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_FIND);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not requested");
        return ERROR;
    }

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

LOCAL STATUS
routerManagerSubscribe(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVGR evgr, MAJOR_VERSION majVer, EVENT ev)
{
    SRVC_NODE* pSn;
    EVGR_NODE* pEvGrN;
    EV_NODE* pEvN;

    (void)majVer;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-SA [0x%04X] subscribe event "
        "[0x%04X:0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        ev,
        evgr,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_FIND);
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

    return OK;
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

LOCAL STATUS routerManagerUnsubscribe(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVGR evgr)
{
    (void)pRm;
    (void)serv;
    (void)inst;
    (void)evgr;

    /* TODO: functionality to be implemented */

    return OK;
}

/*******************************************************************************
 *
 * routerManagerNotify - release event in event group
 *
 * This routine is used to send a notification on the specified event
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerNotify(ROUTER_MANAGER* pRm, SERVICE serv, INSTANCE inst, EVENT ev, SOMEIP_PAYLOAD* pPld)
{
    STATUS rc;
    SRVC_NODE* pSn;
    EV_NODE* pEvN;

    SOMEIP_DBG(SOMEIP_DBG_NOTIF,
        "SOME/IP-RM [0x%04X] notify "
        "[0x%04X:0x%04X:0x%04X]",
        pRm->pSvc->clntId,
        ev,
        serv,
        inst);

    pSn = svcFindService(pRm->pSvc, serv, inst, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Service not offered [0x%04X:0x%04X]", serv, inst);
        return ERROR;
    }

    pEvN = svcFindEvInSn(pSn, ev);
    if (NULL == pEvN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event not offered [0x%04X]", ev);
        return ERROR;
    }

    rc = routerManagerEvSet(pRm, pSn, pEvN, pPld);

    return rc;
}

/*******************************************************************************
 *
 * routerManagerEvSet - setup the event
 *
 * This routine is used to setup the specified event with the specified payload.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerEvSet(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, EV_NODE* pEvn, SOMEIP_PAYLOAD* pPld)
{
    STATUS rc;
    SOMEIP_MESSAGE* pMsgLoc;
    SOMEIP_MESSAGE* pMsgNet;
    BOOL bRc;

    /* update the payload, adjust the message legth */

    if (NULL != pEvn->pInfo->pMsgNet->pPld) {
        someipPayloadDelete(pEvn->pInfo->pMsgNet->pPld);
    }
    pEvn->pInfo->pMsgNet->pPld = pPld;
    pEvn->pInfo->pMsgNet->pHdr->length = SOMEIP_HEADER_SIZE + pPld->size;

    /* serialize the message once, when the new payload is updated */

    pMsgNet = pEvn->pInfo->pMsgNet;

    /* serialize network message */

    pMsgNet->pSer->pReset(pMsgNet->pSer);
    bRc = someipMessageHeaderSerial(pMsgNet); /* serialize header */
    bRc |= pMsgNet->pSer->pSerStr(pMsgNet->pSer, (uint8_t*)pMsgNet->pPld->pData, (uint32_t)pMsgNet->pPld->size);
    if (!bRc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-RM could not serialize event");
        return ERROR;
    }

    pMsgLoc = pEvn->pInfo->pMsgLoc;
    pMsgLoc->pHdr->length = SOMEIP_HEADER_DEF_LENGTH + (LENGTH)pPld->size;
    (void)memcpy(pMsgLoc->pData, pMsgLoc->pHdr, sizeof(SOMEIP_HEADER));

    pEvn->pInfo->pMsgLoc->pPld = pPld;
    if (pPld->size > 0) {
        (void)memcpy(pMsgLoc->pData + sizeof(SOMEIP_HEADER), pPld->pData, pPld->size);
    }
    pMsgLoc->pSer->pos = sizeof(SOMEIP_HEADER) + pPld->size;

    /* TODO diovan send once or start cyclic */

    rc = routerManagerEvSend(pRm, pSn, pEvn);

    return rc;
}

/*******************************************************************************
 *
 * routerManagerEvSendToSub - send event to subscriber
 *
 * This routine is used to send notification message on the specified subscriber.
 *
 * RETURNS: STATUS
 * - ERROR - cannot send message
 * - OK - operation succeeded
 */

LOCAL STATUS
routerManagerEvSendToSub(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, EV_NODE* pEvn, EVGR_NODE* pEgn, SUBS_NODE* pSbn)
{
    STATUS rc;
    SOMEIP_MESSAGE* pMsg;

    (void)pEgn;
    pMsg = pEvn->pInfo->pMsgNet;

    /* local subscriber */

    if (SOMEIP_CLIENT_INVALID != pSbn->info.clntInfo.clnt) {
        pRm->pLclSrvEp->destId = pSbn->info.clntInfo.clnt;
        rc = localServerEndpointSend(
            pRm->pLclSrvEp, pEvn->pInfo->pMsgLoc->pSer->pData, pEvn->pInfo->pMsgLoc->pSer->pos);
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

        pRmtEpN = tcpServerGetRmtEpByAddr(pSbn->pTcpEp, &pSbn->info.clntInfo.addr);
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
 * routerManagerAppEvSend - send event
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

LOCAL STATUS routerManagerEvSend(ROUTER_MANAGER* pRm, SRVC_NODE* pSn, EV_NODE* pEvn)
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
            routerManagerEvSendToSub(pRm, pSn, pEvn, pEgn, pSbn);
        }
    }
    return OK;
}

/*******************************************************************************
 *
 * routerManagerRegSubClient - server register subscribed client to event group
 *
 * This routine is used to handle the subscription of a specific client to server
 * offering an event inside an event group. Create subscription node and create
 * notification path.
 *
 * RETURNS: STATUS
 * - ERROR - cannot add subscription of the client
 * - OK - operation succeeded
 */

LOCAL STATUS routerManagerRegSubClient(ROUTER_MANAGER* pRm, EVGR_ENTRY* pEe, OPT_LST* pOptLst, RM_SUBS_NODE* pSubN)
{
    SRVC_NODE* pSn;
    SUBS_CLNT subInfo;
    EVGR_NODE* pEgn;
    SUBS_NODE* pSbn;
    ADDR_INFO addr;
    OPTION* pOp;
    OP_IPV4_6* pIpOp;
    ENDP_TYPE epType;
    STATUS rc;

    pSn = svcFindService(pRm->pSvc, pEe->service, pEe->instance, SRV_OFFER);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "No event group service [0x%04X:0x%04x] found", pEe->service, pEe->instance);
        return ERROR;
    }

    pEgn = svcFindEvgrNode(&pSn->evGrList, pSubN->info.evgr.evgr);
    if (NULL == pSn) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG,
            "No event group [0x%04X:0x%04x:0x%04x] found",
            pEe->service,
            pEe->instance,
            pSubN->info.evgr.evgr);
        return ERROR;
    }

    pOp = pOptLst->slh_first->pOption;
    pIpOp = pOp->pSpec;
    rc = svcSdGetEpAddr(pRm->pSvc, pIpOp, &addr, &epType);
    if (rc != OK) {
        return rc;
    }

    subInfo.clnt = pSubN->info.clnt.clnt;
    subInfo.addr = addr;
    subInfo.loc = epType;
    subInfo.port = pIpOp->port;
    subInfo.proto = (SD_OPTION_PROTO)pIpOp->proto;

    pSbn = svcSrvFindEvgrSub(&pEgn->pInfo->subsList, &subInfo);

    if (SOMEIP_SD_TTL_EXP != pEe->ttl) {
        /* subscribe event group */

        if (NULL != pSbn) {
            SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Client already subscribed to Service [0x%04X:0x%04X]", pSn->serv, pSn->inst);
            return OK;
        }

        pSbn = svcSrvAddSubs(pSn, pEgn, &subInfo);
        if (NULL == pSbn) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR,
                "Can not create subscription client on server to "
                "Service [0x%04X:0x%04X]",
                pSn->serv,
                pSn->inst);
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

#endif
