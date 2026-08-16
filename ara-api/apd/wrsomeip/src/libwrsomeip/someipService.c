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
#include <wrsomeip/serviceApplication.h>
#include <wrsomeip/tcpClientEndpoint.h>
#include <wrsomeip/tcpServerEndpoint.h>
#include <wrsomeip/udpClientEndpoint.h>
#include <wrsomeip/udpServerEndpoint.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>
#include <wrsomeip/someipService.h>

/* forward declarations */

LOCAL int svcEndpRecvThrCreate(pthread_t* pThrId, void* pEp, THR_FUNC_PTR pRtn, char* thrName);
LOCAL TCP_SRV_EPOINT* svcTcpSrvEpCreate(SRVC_NODE* pSn, uint16_t port, pthread_t* thrId);
LOCAL UDP_SRV_EPOINT* svcUdpSrvEpCreate(SRVC_NODE* pSn, uint16_t port, pthread_t* threadID);
LOCAL LCL_CLNT_EPOINT* svcLclClntEpCreate(SRVC_NODE* pSn, uint16_t port);
LOCAL TCP_CLNT_EPOINT* svcTcpClntEpCreate(SRVC_NODE* pSn,
    uint16_t port,
    uint16_t lPort,
    ADDR_INFO* pSrvAddr,
    pthread_t* thrId);
LOCAL UDP_CLNT_EPOINT* svcUdpClntEpCreate(SRVC_NODE* pSn,
    uint16_t port,
    uint16_t lPort,
    ADDR_INFO* pSrvAddr,
    pthread_t* threadID);
LOCAL ENDP_NODE* svcServNodeSrvEpCreate(SRVC_NODE* pSn, uint16_t port, ENDP_TYPE epType);
LOCAL ENDP_NODE* svcServNodeClntEpCreate(SRVC_NODE* pSn, uint16_t port, ADDR_INFO* pSrvAddr, ENDP_TYPE epType);
LOCAL void svcTcpSrvRcvCbk(TCP_RMT_EP_NODE* pRmtEpN, uint8_t* pBuf, int len);
LOCAL STATUS svcTpRxBufInit(SOMEIP_SVC* pSvc);
LOCAL void svcTpRxBufDelete(SOMEIP_SVC* pSvc);
LOCAL SERV_APP_TP_RX_BUF* svcTpRxBufFind(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx);
LOCAL void svcTpRxBufSetEmpty(SOMEIP_SVC* pSvc, SERV_APP_TP_RX_BUF* pTpRxBuf);
LOCAL STATUS svcTpRxBufUpdate(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx, SERV_APP_TP_RX_BUF* pTpRxBuf);
LOCAL STATUS svcTpRxBufSaveSeg(SERV_APP_TP_RX_BUF* pTpRxBuf, uint32_t start, uint32_t len);
LOCAL STATUS svcTpRxBufReorder(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx, SERV_APP_TP_RX_BUF* pTpRxBuf);
LOCAL STATUS svcTpRxMsgProc(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx);
LOCAL STATUS svcTpRxOnMessage(SOMEIP_SVC* pSvc, SERV_APP_TP_RX_BUF* pTpRxBuf);
LOCAL SA_USED_PORT_NODE* svcUsedPortFind(SOMEIP_SVC* pSvc, BOOL rel, uint16_t port);
LOCAL SA_USED_PORT_NODE* svcAllocClntPort(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, BOOL rel, uint16_t port);
LOCAL void svcFreeClntPort(SOMEIP_SVC* pSvc, BOOL rel, uint16_t port);
LOCAL STATUS svcGetClientPort(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, BOOL rel, uint16_t* port);
LOCAL void svcTcpAcceptCbk(TCP_RMT_EP_NODE* pRmtEpN);
LOCAL void svcUdpSrvRcvCbk(UDP_SRV_EPOINT* pSrvEp, uint8_t* pData, int len);
LOCAL void svcTcpClntRcvCbk(TCP_CLNT_EPOINT* pClntEp, uint8_t* pData, int len);
LOCAL void svcUdpClntRcvCbk(UDP_CLNT_EPOINT* pClntEp, uint8_t* pData, int len);
LOCAL STATUS svcSendOnEndpoint(SOMEIP_MESSAGE* pMsg);
LOCAL REM_CLNT_NODE* svcRemClntFind(SRVC_NODE* pSn, CLIENT clnt);
LOCAL STATUS svcRemClntSave(SRVC_NODE* pSn, CLIENT clnt, ADDR_INFO* pAddr, uint16_t port, TCP_RMT_EP_NODE* pRmtEpN);

/*******************************************************************************
 *
 * someipSvcNew - Create services structure
 *
 * This routine is used to create new service data structure for building
 * services list.
 *
 * RETURNS: pointer to the new services structure if successfully create, NULL
 * otherwise (could not alloc memmory)
 */

SOMEIP_SVC* someipSvcNew(BOOL isApp)
{
    SOMEIP_SVC* pSvc;
    STATUS rc;

    pSvc = calloc(1, sizeof(SOMEIP_SVC));
    if (NULL == pSvc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc services structure");
        return NULL;
    }

    rc = svcTpRxBufInit(pSvc);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not initialize TP receive buffers!");
        free(pSvc);
        return NULL;
    }

    if (pthread_mutex_init(&pSvc->srvLstMtx, NULL) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not init mutex for services list.");
        free(pSvc);
        return NULL;
    }

    pSvc->isApp = isApp; /* ServiceApplication or RouterManager */
#if SOMEIP_USE_RM_COM
    pSvc->bEvEp = !pSvc->isApp; /* event endpoint handling in RouterManager */
#else
    pSvc->bEvEp = pSvc->isApp; /* event endpoint handling in ServiceApp */
#endif

    pSvc->session = SOMEIP_SESSION_ID_INIT;
    pSvc->bSesHnd = SOMEIP_SESSION_HND_DEF;

    SLIST_INIT(&pSvc->srvLst); /* services list */
    SLIST_INIT(&pSvc->servEPLst); /* server endpoints list */
    SLIST_INIT(&pSvc->clntEPLst); /* client endpoints list */
    SLIST_INIT(&pSvc->usedPortList); /* used port list */

    return pSvc;
}

/*******************************************************************************
 *
 * someipSvcDelete - delete service structure
 *
 * This routine is used to delete the services structure.
 *
 * RETURNS: N/A
 */

void someipSvcDelete(SOMEIP_SVC* pSvc)
{
    ENDP_NODE* pEpn;
    int pthreadStatus;

    /* remove services and endpoints */

    pthread_mutex_lock(&pSvc->srvLstMtx);
    while (!SLIST_EMPTY(&(pSvc->srvLst))) {
        SRVC_NODE* pSn;
        pSn = SLIST_FIRST(&(pSvc->srvLst));
        SLIST_REMOVE_HEAD(&(pSvc->srvLst), node);
        svcServNodeDelete(pSn);
        free(pSn);
    }
    pthread_mutex_unlock(&pSvc->srvLstMtx);

    while (!SLIST_EMPTY(&(pSvc->servEPLst))) {
        pEpn = SLIST_FIRST(&(pSvc->servEPLst));

        /* stop receiver threads, join and clean the end points */

        if (ENDP_UDP == pEpn->type) {
            udpServerEndpointStop((UDP_SRV_EPOINT*)pEpn->pEP);
            pthreadStatus = pthread_join(pEpn->threadID, NULL);
            if (pthreadStatus != 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOMEIP_SVC: error UDP server end point join");
            }
            udpServerEndpointDelete((UDP_SRV_EPOINT*)pEpn->pEP);
        } else if (ENDP_TCP == pEpn->type) {
            tcpServerEndpointStop((TCP_SRV_EPOINT*)pEpn->pEP);
            pthreadStatus = pthread_join(pEpn->threadID, NULL);
            if (pthreadStatus != 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOMEIP_SVC: error TCP server end point join");
            }
            tcpServerEndpointDelete((TCP_SRV_EPOINT*)pEpn->pEP);
        } else if (ENDP_LOCAL == pEpn->type) {
            localServerEndpointStop((LCL_SRV_EPOINT*)pEpn->pEP);
            pthreadStatus = pthread_join(pEpn->threadID, NULL);
            if (pthreadStatus != 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOMEIP_SVC: error local server end point join");
            }
            localServerEndpointDelete((LCL_SRV_EPOINT*)pEpn->pEP);
        }

        SLIST_REMOVE_HEAD(&(pSvc->servEPLst), node);
        free(pEpn);
    }

    while (!SLIST_EMPTY(&(pSvc->clntEPLst))) {
        pEpn = SLIST_FIRST(&(pSvc->clntEPLst));

        /* stop receiver threads, join and clean the end points */

        if (ENDP_UDP == pEpn->type) {
            udpClientEndpointStop((UDP_CLNT_EPOINT*)pEpn->pEP);
            pthreadStatus = pthread_join(pEpn->threadID, NULL);
            if (pthreadStatus != 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOMEIP_SVC: error udp client end point join");
            }
            svcFreeClntPort(pSvc, FALSE, ((UDP_CLNT_EPOINT*)pEpn->pEP)->lPort);
            udpClientEndpointDelete((UDP_CLNT_EPOINT*)pEpn->pEP);
        } else if (ENDP_TCP == pEpn->type) {
            tcpClientEndpointStop((TCP_CLNT_EPOINT*)pEpn->pEP);
            pthreadStatus = pthread_join(pEpn->threadID, NULL);
            if (pthreadStatus != 0) {
                SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOMEIP_SVC: error tcp client end point join");
            }
            svcFreeClntPort(pSvc, TRUE, ((TCP_CLNT_EPOINT*)pEpn->pEP)->lPort);
            tcpClientEndpointDelete((TCP_CLNT_EPOINT*)pEpn->pEP);
        } else if (ENDP_LOCAL == pEpn->type) {
            localClientEndpointDelete((LCL_CLNT_EPOINT*)pEpn->pEP);
        }
        if (!SLIST_EMPTY(&(pSvc->clntEPLst))) {
            SLIST_REMOVE_HEAD(&(pSvc->clntEPLst), node);
        }
        free(pEpn);
    }

    someipConfigCleanup(&pSvc->cfg);

    (void)pthread_mutex_destroy(&pSvc->srvLstMtx);
    free(pSvc);
}

/*******************************************************************************
 *
 * svcServNodeCreate - Create service node
 *
 * This routine is used to create new generic service node.
 *
 * RETURNS: pointer to the new service node if successfully create, NULL
 * otherwise (could not alloc memory)
 */

SRVC_NODE* svcServNodeCreate(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, MAJOR_VERSION majVer, MINOR_VERSION minVer)
{
    SRVC_NODE* pSn;
    SOMEIP_SERVICE* pSrvCfg;

    pSrvCfg = someipCfgFindServ(&pSvc->cfg, serv, inst);
    if (NULL == pSrvCfg) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Service configuration not found for [0x%04X:0x%04X]!", serv, inst);
    }

    /* add the service to the list of services */

    pSn = calloc(1, sizeof(SRVC_NODE));

    if (pSn == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc service node");
        return NULL;
    }

    pSn->pSvc = pSvc;
    pSn->serv = serv;
    pSn->inst = inst;
    pSn->majVer = majVer;
    pSn->minVer = minVer;
    pSn->srvType = SRV_UNKNOWN;
    pSn->pCfg = pSrvCfg;

    pthread_mutex_lock(&pSvc->srvLstMtx);
    SLIST_INSERT_HEAD(&(pSvc->srvLst), pSn, node);
    pthread_mutex_unlock(&pSvc->srvLstMtx);

    return pSn;
}

/*******************************************************************************
 *
 * svcServNodeDelete - delete service node
 *
 * This routine is used to delete the specified service node.
 *
 * RETURNS: N/A
 */

void svcServNodeRemove(SRVC_NODE* pSn)
{
    SOMEIP_SVC* pSvc;

    pSvc = pSn->pSvc;
    pthread_mutex_lock(&pSvc->srvLstMtx);
    SLIST_REMOVE(&pSvc->srvLst, pSn, srvcNode, node);
    pthread_mutex_unlock(&pSvc->srvLstMtx);
    svcServNodeDelete(pSn);
    free(pSn);
}

/*******************************************************************************
 *
 * svcDelServNode - deallocates entire memory of SRVC_NODE
 *
 * This routine is completely deallocate the entire memory of SRVC_NODE
 *
 * RETURNS: N/A
 */

void svcServNodeDelete(SRVC_NODE* pSn)
{
    EV_NODE* pEvN;
    SUBS_NODE* pSubN;

    /* clear event groups */

    while (!SLIST_EMPTY(&(pSn->evGrList))) {
        EVGR_NODE* pEgN;
        pEgN = SLIST_FIRST(&(pSn->evGrList));
        SLIST_REMOVE_HEAD(&(pSn->evGrList), node);

        /* handle subscriptions list */

        while (!SLIST_EMPTY(&(pEgN->pInfo->subsList))) {
            pSubN = SLIST_FIRST(&(pEgN->pInfo->subsList));
            SLIST_REMOVE_HEAD(&(pEgN->pInfo->subsList), node);
            free(pSubN);
        }

        /* handle events list */

        while (!SLIST_EMPTY(&(pEgN->pInfo->evList))) {
            pEvN = SLIST_FIRST(&(pEgN->pInfo->evList));
            SLIST_REMOVE_HEAD(&(pEgN->pInfo->evList), node);
            free(pEvN);
        }

        free(pEgN);
    }

    /* detach client */

    if (pSn->srvType == SRV_FIND) {
        svcServNodeClntEpDettach(pSn);
    } else if (pSn->srvType == SRV_OFFER) {
        svcServNodeSrvEpDettach(pSn);
    }
}

/*******************************************************************************
 *
 * svcFindService - find service node in list
 *
 * This routine is used to find a service in a list based on the service ID,
 * instance ID and service type
 *
 * RETURNS:
 * - SRVC_NODE *: found the node
 * - NULL: can not find the node
 */

SRVC_NODE* svcFindService(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, SERVICE_TYPE svcType)
{
    SRVC_NODE* pSNode = NULL;

    pthread_mutex_lock(&pSvc->srvLstMtx);
    SLIST_FOREACH(pSNode, &pSvc->srvLst, node)
    {
        if ((pSNode->serv == serv) && (pSNode->inst == inst) && ((pSNode->srvType & svcType) != 0)) {
            pthread_mutex_unlock(&pSvc->srvLstMtx);
            return pSNode;
        }
    }
    pthread_mutex_unlock(&pSvc->srvLstMtx);
    return pSNode;
}

/*******************************************************************************
 *
 * svcFindServiceByEp - find service node by endpoint
 *
 * This routine is used to find a service in a list based on the service ID and
 * endpoint.
 *
 * RETURNS:
 * - SRVC_NODE *: found the node
 * - NULL: can not find the node
 */

SRVC_NODE* svcFindServiceByEp(SOMEIP_SVC* pSvc, SERVICE serv, void* pEp)
{
    SRVC_NODE* pSNode = NULL;

    pthread_mutex_lock(&pSvc->srvLstMtx);
    SLIST_FOREACH(pSNode, &pSvc->srvLst, node)
    {
        if ((pSNode->serv == serv) && (NULL != pSNode->pEpn) && (pSNode->pEpn->pEP == pEp)) {
            pthread_mutex_unlock(&pSvc->srvLstMtx);
            return pSNode;
        }
    }
    pthread_mutex_unlock(&pSvc->srvLstMtx);
    return pSNode;
}

/*******************************************************************************
 *
 * svcFindEndp - find endpoint node in list
 *
 * This routine is used to find an endpoint in a list based on the port,
 * port and endpoint type
 *
 * RETURNS:
 * - ENDP_NODE *: found the node
 * - NULL: can not find the node
 */

ENDP_NODE* svcFindEndp(endpList_t* pList, uint16_t port, ENDP_TYPE endpType)
{
    ENDP_NODE* pENode = NULL;

    SLIST_FOREACH(pENode, pList, node)
    {
        if ((pENode->type == endpType) && (pENode->port == port)) {
            return pENode;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcFindEvInSn - find event in service node events list
 *
 * This routine is used to find an event inside the service node events list
 *
 * RETURNS: pointer to the event node if found, NULL otherwise
 */

EV_NODE* svcFindEvInSn(SRVC_NODE* pSn, EVENT ev)
{
    EV_NODE* pEvN = NULL;

    SLIST_FOREACH(pEvN, &pSn->evList, node)
    {
        if (pEvN->pInfo->id == ev) {
            return pEvN;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcFindEvGrInSn - find event group in service node eventgroups list
 *
 * This routine is used to find a specific event group inside a service node
 * event groups list.
 *
 * RETURNS: pointer to the event group node if found, NULL otherwise
 */

EVGR_NODE* svcFindEvGrInSn(SRVC_NODE* pSn, EVGR evgr)
{
    EVGR_NODE* pEvGrN = NULL;

    SLIST_FOREACH(pEvGrN, &pSn->evGrList, node)
    {
        if (pEvGrN->pInfo->id == evgr) {
            return pEvGrN;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcCfgGetEv - get event configuration in service
 *
 * This routine is used to get event parameters from the configuration.
 *
 * RETURNS: pointer to the event if found, NULL otherwise
 */

LOCAL SOMEIP_EVENT* svcCfgGetEv(SRVC_NODE* pSn, EVENT ev)
{
    SOMEIP_SERVICE* pCfg;
    uint32_t i;

    pCfg = pSn->pCfg;
    if (NULL == pCfg) /* requested event doesn't have a config */
    {
        return NULL;
    }

    for (i = 0; i < pCfg->nrEvents; i++) {
        if (pCfg->pEvents[i].event == ev) {
            return &pCfg->pEvents[i];
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcCfgGetEvgr - get event configuration in service
 *
 * This routine is used to get event group parameters from the configuration.
 *
 * RETURNS: pointer to the event group configuration if found, NULL otherwise.
 */

LOCAL SOMEIP_EVENTGROUP* svcCfgGetEvgr(SRVC_NODE* pSn, EVGR evgr)
{
    SOMEIP_SERVICE* pCfg;
    uint32_t i;

    pCfg = pSn->pCfg;

    if (NULL == pCfg) /* requested event group doesn't have a config */
    {
        return NULL;
    }

    for (i = 0; i < pCfg->nrEvgr; i++) {
        if (pCfg->pEvgr[i].evgr == evgr) {
            return &pCfg->pEvgr[i];
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcCreateEvNode - create event node in service node events list
 *
 * This routine is used create a new event node inside events list of service
 * node.
 *
 * RETURNS: pointer to the event node if created, NULL otherwise (configuration
 * not found, cold not alloc memory)
 */

EV_NODE* svcCreateEvNode(SRVC_NODE* pSn, EVENT ev, BOOL isFld)
{
    EV_NODE* pEvN;
    SOMEIP_EVENT* pCfgEv;
    EV_INFO* pEv;

    /* event conf is needed for the notifier service */

    pCfgEv = svcCfgGetEv(pSn, ev);
    if ((pSn->srvType == SRV_OFFER) && (NULL == pCfgEv)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event [0x%04X] configuration not found ", ev);
        return NULL;
    }

    pEvN = calloc(1, sizeof(EV_NODE));
    if (NULL == pEvN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc event node [%d]", ev);
        return NULL;
    }

    pEvN->pInfo = calloc(1, sizeof(EV_INFO));
    if (NULL == pEvN->pInfo) {
        free(pEvN);
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc event pInfo [%d]", ev);
        return NULL;
    }
    pEv = pEvN->pInfo;

    pEv->id = ev;
    pEv->isOff = (pSn->srvType == SRV_OFFER);
    pEv->isFld = isFld;
    pEv->pCfg = pCfgEv;
    SLIST_INSERT_HEAD(&pSn->evList, pEvN, node);

    if (pEv->isOff) {
        pEv->pMsgLoc = someipCreateNotifMsg(pEvN->pInfo->pCfg->isReliable);
        pEv->pMsgNet = someipCreateNotifMsg(pEvN->pInfo->pCfg->isReliable);
        if (NULL != pEv->pMsgLoc) {
            pEv->pMsgLoc->pHdr->service = pSn->serv;
            pEv->pMsgLoc->pHdr->instance = pSn->inst;
            pEv->pMsgLoc->pHdr->method = ev;
            pEv->pMsgLoc->pHdr->client = pSn->pSvc->clntId;
        }

        if (NULL != pEv->pMsgNet) {
            pEv->pMsgNet->pHdr->service = pSn->serv;
            pEv->pMsgNet->pHdr->instance = pSn->inst;
            pEv->pMsgNet->pHdr->method = ev;
            pEv->pMsgNet->pHdr->client = pSn->pSvc->clntId;
        }
    }

    return pEvN;
}

/*******************************************************************************
 *
 * svcCreateEvgrNode - create event group node service node
 *
 * This routine is used to create a new event group inside a service node.
 *
 * RETURNS: pointer to the new event group node if create, NULL otherwise
 * (configuration error, could not alloc memory).
 */

EVGR_NODE* svcCreateEvgrNode(SRVC_NODE* pSn, EVGR evgr)
{
    EVGR_NODE* pEvgrN;
    SOMEIP_EVENTGROUP* pCfgEvgr;

    /* evgr config is needed for the notifier service */

    pCfgEvgr = svcCfgGetEvgr(pSn, evgr);
    if ((pSn->srvType == SRV_OFFER) && (NULL == pCfgEvgr)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Event group [0x%04X] configuration not found ", evgr);
        return NULL;
    }

    pEvgrN = calloc(1, sizeof(EVGR_NODE));
    if (NULL == pEvgrN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc event group node [0x%04X]", evgr);
        return NULL;
    }

    pEvgrN->pInfo = calloc(1, sizeof(EVGR_INFO));
    if (NULL == pEvgrN->pInfo) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc event group pInfo [0x%04X]", evgr);
        free(pEvgrN);
        return NULL;
    }

    SLIST_INIT(&pEvgrN->pInfo->evList);
    SLIST_INIT(&pEvgrN->pInfo->subsList);
    pEvgrN->pInfo->id = evgr;
    pEvgrN->pInfo->state = SUBS_STATE_PENDING;
    pEvgrN->pInfo->pCfg = pCfgEvgr;
    memset(&pEvgrN->pInfo->subInfo, 0, sizeof(SUBS_CLNT));
    SLIST_INSERT_HEAD(&pSn->evGrList, pEvgrN, node);

    return pEvgrN;
}

/*******************************************************************************
 *
 * svcFindEvInEvgrN - find event in event group node events list
 *
 * This routine is used to find an event inside the events list belonging to the
 * specified event group node.
 *
 * RETURNS: pointer to the event node if found, NULL otherwise.
 */

EV_NODE* svcFindEvInEvgrN(EVGR_NODE* pEvGrN, EVENT ev)
{
    EV_NODE* pEvN = NULL;

    SLIST_FOREACH(pEvN, &pEvGrN->pInfo->evList, node)
    {
        if (pEvN->pInfo->id == ev) {
            return pEvN;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcRegisterEv - register event
 *
 * This routine is used to register an event on a service node, for the specified
 * event group.
 *
 * RETURNS: STATUS
 * - ERROR - cannot create offer service message
 * - OK - operation succeeded
 */

STATUS svcRegisterEv(SRVC_NODE* pSn, EV_NODE* pEvN, EVGR_NODE* pEvgrN)
{
    STATUS rc;
    UDP_SRV_EPOINT* pMcastEp;
    EV_NODE* pEvNTmp;

    if (SRV_OFFER == pSn->srvType) /* offered service */
    {
        pEvN->pInfo->isOff = TRUE;

        if (pSn->pSvc->bEvEp) /* endpoint handling in RM or SA */
        {
            /* create multicast endpoint on the event group if needed */

            if (pEvgrN->pInfo->pCfg->isMcast && (NULL == pEvgrN->pInfo->pMcEp)) {
                pMcastEp = udpServerEndpointNew();
                if (NULL == pMcastEp) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Could not alloc mcast endp on event group "
                        "[%d]",
                        pEvgrN->pInfo->id);
                    return ERROR;
                }

                pMcastEp->pItsApp = pSn;
                pMcastEp->mcast = TRUE;
                pMcastEp->pUnicast = pSn->pSvc->cfg.pUnicast;
                pMcastEp->pMulticast = pEvgrN->pInfo->pCfg->pMcastAddr;
                pMcastEp->lPort = pEvgrN->pInfo->pCfg->mcastPort;
                pMcastEp->pRcvCbk = svcUdpSrvRcvCbk;

                rc = udpServerEndpointCreate(pMcastEp);
                if (OK != rc) {
                    SOMEIP_LOG(SOMEIP_LOG_ERROR,
                        "Could not create mcast endp on event group "
                        "[%d]",
                        pEvgrN->pInfo->id);
                    udpServerEndpointDelete(pMcastEp);
                    return ERROR;
                }

                pEvgrN->pInfo->epType = ENDP_UDP;
                pEvgrN->pInfo->pMcEp = pMcastEp;
            }
        }
    } else {
        pEvN->pInfo->isOff = FALSE;
    }

    /* add event to the list of events on the event group */

    pEvNTmp = svcFindEvInEvgrN(pEvgrN, pEvN->pInfo->id);
    if (NULL != pEvNTmp) /* already attached */
    {
        return OK;
    }

    pEvNTmp = calloc(1, sizeof(EV_NODE));
    if (NULL == pEvNTmp) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Could not alloc event [%d] node in group's [%d] events "
            "list",
            pEvN->pInfo->id,
            pEvgrN->pInfo->id);
        return ERROR;
    }

    pEvNTmp->pInfo = pEvN->pInfo; /* reference pInfo in service's events list */
    SLIST_INSERT_HEAD(&pEvgrN->pInfo->evList, pEvNTmp, node);

    return OK;
}

/*******************************************************************************
 *
 * svcUnregisterEv - unregister event
 *
 * This routine is used to unregister an event on service node for the specified
 * event group.
 *
 * RETURNS: STATUS
 * - ERROR - cannot unregister
 * - OK - operation succeeded
 */

STATUS svcUnregisterEv(SRVC_NODE* pSn, EV_NODE* pEvN, EVGR_NODE* pEvgrN)
{
    (void)pSn;
    (void)pEvN;
    (void)pEvgrN;

    /* remove event from event group's events list */

    /* remove event group from service's event group list, if no other event */

    /* remove event from service's events list */

    return OK;
}

/*******************************************************************************
 *
 * svcFindEvgrNode - find EventGroup node in list
 *
 * This routine is used to find a eventgroup in a list using the EventGroup ID
 *
 * RETURNS:
 * - EVGR_NODE *: found the node
 * - NULL: can not find the node
 */

EVGR_NODE* svcFindEvgrNode(evgrList_t* pEvgrLst, SD_EVENT_GROUP evgr)
{
    EVGR_NODE* pEgn = NULL;

    SLIST_FOREACH(pEgn, pEvgrLst, node)
    {
        if (pEgn->pInfo->id == evgr) {
            return pEgn;
        }
    }

    return NULL;
}

/*******************************************************************************
 *
 * svcSrvFindEvgrSub - server find event group subscription of a client
 *
 * This routine is used to walk through subscribed clients on a specific event
 * group.
 *
 * RETURNS:
 * - subscription node - if found
 * - NULL - if not found
 */

SUBS_NODE* svcSrvFindEvgrSub(SUBS_LST* pSubsList, SUBS_CLNT* pSubInfo)
{
    SUBS_NODE* pSbn = NULL;

    SLIST_FOREACH(pSbn, pSubsList, node)
    {
        /* for local subscriptions client id is considered */

        if (pSbn->info.clntInfo.loc == ENDP_LOCAL) {
            if (pSbn->info.clntInfo.clnt == pSubInfo->clnt) {
                return pSbn;
            }
        } else /* remote subscriptions are based on client address */
        {
            if (0 == memcmp(&pSbn->info.clntInfo.addr, &pSubInfo->addr, sizeof(ADDR_INFO))) {
                return pSbn;
            }
        }
    }

    return NULL;
}

/*******************************************************************************
 *
 * svcSrvAddSubs - add subscription on event group
 *
 * Add client subscription on event group for current service.
 *
 * Notifications will be sent based on the communication channel:
 * - LOCAL: use localServerEndpoint with target client id
 * - UDP: use udpServerEndpoint with target client address
 * - TCP: TOBE defined
 *
 * RETURNS:
 * - subscription node - if created
 * - NULL - if not created
 */

SUBS_NODE* svcSrvAddSubs(SRVC_NODE* pSn, EVGR_NODE* pEgn, SUBS_CLNT* pSubInfo)
{
    SUBS_NODE* pSbn;

    (void)pSn;

    pSbn = calloc(1, sizeof(SUBS_NODE));
    if (pSbn == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc for client subscription");
        return NULL;
    }
    SLIST_NEXT(pSbn, node) = NULL;
    pSbn->info.clntInfo = *pSubInfo;

    SLIST_INSERT_HEAD(&pEgn->pInfo->subsList, pSbn, node);

    return pSbn;
}

/*******************************************************************************
 *
 * svcSrvRemSubs - remove subscription from event group
 *
 * Remove client subscription from event group for current service.
 *
 * RETURNS: STATUS
 * - OK - subscription removed
 * - ERROR - subscription not found
 */

void svcSrvRemSubs(SRVC_NODE* pSn, EVGR_NODE* pEgn, SUBS_NODE* pSbn)
{
    (void)pSn;

    SLIST_REMOVE(&(pEgn->pInfo->subsList), pSbn, subsNode, node);
    free(pSbn);
}

/*******************************************************************************
 *
 * svcEndpRecvThrCreate - create endpoint receiving thread
 *
 * This routine is used to create a server endpoint receiving thread.
 *
 * RETURNS: OK if thread successfully created, error code otherwise (code
 * returned by pthread_create or pthread_setname_np, depending on what fails
 * first.
 */

int svcEndpRecvThrCreate(pthread_t* pThrId, void* pEp, THR_FUNC_PTR pRtn, char* thrName)
{
    int rc;

    rc = someipThreadCreate(pThrId, pRtn, pEp, thrName);
    if (rc != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can't create thread, err: %d", rc);
        return rc;
    }

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Spawn tServiceApp with ID : 0x%lx", *pThrId);

    return OK;
}

/*******************************************************************************
 *
 * svcTcpSrvEpCreate - create TCP server endpoint
 *
 * This routine is used to create a TCP server endpoint on the specified port.
 *
 * RETURNS: pointer to the TCP endpoint, or NULL if can not create endpoint
 */

LOCAL TCP_SRV_EPOINT* svcTcpSrvEpCreate(SRVC_NODE* pSn, uint16_t port, pthread_t* thrId)
{
    TCP_SRV_EPOINT* pTcpEp;
    STATUS rc;
    char thrName[SOMEIP_PTHREAD_NAME_LENGTH] = {0};

    pTcpEp = tcpServerEndpointNew();
    if (pTcpEp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc TCP endpoint.");
        return NULL;
    }

    pTcpEp->pUnicast = pSn->pSvc->cfg.pUnicast;
    pTcpEp->lPort = port;
    pTcpEp->pRcvCbk = svcTcpSrvRcvCbk;
    pTcpEp->pAcceptCbk = svcTcpAcceptCbk;
    pTcpEp->pItsApp = (void*)pSn->pSvc;

    rc = tcpServerEndpointCreate(pTcpEp);
    if (rc == ERROR) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create TCP endpoint.");
        tcpServerEndpointDelete(pTcpEp);
        return NULL;
    }

    (void)snprintf(thrName, SOMEIP_PTHREAD_NAME_LENGTH, "sipTCPSrv%u", port);
    rc = svcEndpRecvThrCreate(thrId, pTcpEp, (THR_FUNC_PTR)tcpSrvEpLstnThrd, thrName);

    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not start TCP endpoint receive thread.");
        tcpServerEndpointDelete(pTcpEp);
        return NULL;
    }

    return pTcpEp;
}

/*******************************************************************************
 *
 * svcUdpSrvEpCreate - create a new server endpoint
 *
 * This routine is used to create a server endpoint on the specified port.
 *
 * RETURNS: STATUS
 * (ERROR)-cannot create server endpoint (count not alloc memory)
 * (OK)- epoint successufully created
 */

LOCAL UDP_SRV_EPOINT* svcUdpSrvEpCreate(SRVC_NODE* pSn, uint16_t port, pthread_t* threadID)
{
    UDP_SRV_EPOINT* pUdpEp;
    STATUS rc;
    char thrName[SOMEIP_PTHREAD_NAME_LENGTH] = {0};

    pUdpEp = udpServerEndpointNew();
    if (pUdpEp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc UDP endpoint.");
        return NULL;
    }

    pUdpEp->pItsApp = (void*)pSn->pSvc;
    pUdpEp->mcast = FALSE;
    pUdpEp->pUnicast = pSn->pSvc->cfg.pUnicast;
    pUdpEp->lPort = port;
    pUdpEp->pRcvCbk = svcUdpSrvRcvCbk;

    rc = udpServerEndpointCreate(pUdpEp);
    if (rc == ERROR) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create UDP endpoint.");
        udpServerEndpointDelete(pUdpEp);
        return NULL;
    }

    (void)snprintf(thrName, SOMEIP_PTHREAD_NAME_LENGTH, "sipUDPSrv%u", port);
    rc = svcEndpRecvThrCreate(threadID, pUdpEp, (THR_FUNC_PTR)udpSrvEpLstnThrd, thrName);

    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not start UDP endpoint receive thread.");
        udpServerEndpointDelete(pUdpEp);
        return NULL;
    }

    return pUdpEp;
}

/*******************************************************************************
 *
 * svcLclClntEpCreate - create local client endpoint
 *
 * This routine is used to create a local client endpoint on the specified port.
 *
 * RETURNS: pointer to the local client endpoint, or NULL if can not create
 * endpoint
 */

LOCAL LCL_CLNT_EPOINT* svcLclClntEpCreate(SRVC_NODE* pSn, uint16_t port)
{
    LCL_CLNT_EPOINT* pLclEp;
    STATUS rc;

    (void)pSn;

    pLclEp = localClientEndpointNew();
    if (pLclEp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc LOCAL client endpoint.");
        return NULL;
    }

    pLclEp->id = port;

    rc = localClientEndpointCreate(pLclEp);
    if (rc == ERROR) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create local client endpoint.");
        localClientEndpointDelete(pLclEp);
        return NULL;
    }

    /*
     * no need to create receiving thread, response is received on local server
     * endpoint
     */

    return pLclEp;
}

/*******************************************************************************
 *
 * svcTcpClntEpCreate - create TCP client endpoint
 *
 * This routine is used to create a TCP client endpoint on the specified port.
 *
 * RETURNS: pointer to the TCP client endpoint, or NULL if can not create
 * endpoint
 */

LOCAL TCP_CLNT_EPOINT* svcTcpClntEpCreate(SRVC_NODE* pSn,
    uint16_t port,
    uint16_t lPort,
    ADDR_INFO* pSrvAddr,
    pthread_t* thrId)
{
    TCP_CLNT_EPOINT* pTcpEp;
    STATUS rc;
    char thrName[SOMEIP_PTHREAD_NAME_LENGTH] = {0};

    pTcpEp = tcpClientEndpointNew();
    if (pTcpEp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc TCP client endpoint.");
        return NULL;
    }

    pTcpEp->pUnicast = pSn->pSvc->cfg.pUnicast;
    pTcpEp->sAddr = *pSrvAddr;
    pTcpEp->pRcvCbk = svcTcpClntRcvCbk;
    pTcpEp->pItsApp = (void*)pSn->pSvc;
    pTcpEp->lPort = lPort;

    rc = tcpClientEndpointCreate(pTcpEp);
    if (rc == ERROR) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create TCP endpoint.");
        tcpClientEndpointDelete(pTcpEp);
        return NULL;
    }

    (void)snprintf(thrName, SOMEIP_PTHREAD_NAME_LENGTH, "sipTCPCli%u", port);
    rc = svcEndpRecvThrCreate(thrId, pTcpEp, (THR_FUNC_PTR)tcpClientEndpointListenPThread, thrName);

    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not start TCP endpoint receive thread.");
        tcpClientEndpointDelete(pTcpEp);
        return NULL;
    }

    return pTcpEp;
}

/*******************************************************************************
 *
 * svcUdpClntEpCreate - create a new UDP client endpoint
 *
 * This routine is used to create a UDP client endpoint to the specified server.
 *
 * RETURNS: pointer to the new created UDP client endpoint, or NULL if can not
 * create endpoint (could not alloc memory, could not start endpoint or receiving
 * thread.
 */

LOCAL UDP_CLNT_EPOINT* svcUdpClntEpCreate(SRVC_NODE* pSn,
    uint16_t port,
    uint16_t lPort,
    ADDR_INFO* pSrvAddr,
    pthread_t* threadID)
{
    UDP_CLNT_EPOINT* pUdpEp;
    STATUS rc;
    char thrName[SOMEIP_PTHREAD_NAME_LENGTH] = {0};

    pUdpEp = udpClientEndpointNew();
    if (pUdpEp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc UDP endpoint.");
        return NULL;
    }

    pUdpEp->pItsApp = (void*)pSn->pSvc;
    pUdpEp->pUnicast = pSn->pSvc->cfg.pUnicast;
    pUdpEp->lPort = lPort;
    pUdpEp->sAddr = *pSrvAddr;
    pUdpEp->pRcvCbk = svcUdpClntRcvCbk;

    rc = udpClientEndpointCreate(pUdpEp);
    if (rc == ERROR) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create UDP client endpoint.");
        udpClientEndpointDelete(pUdpEp);
        return NULL;
    }

    (void)snprintf(thrName, SOMEIP_PTHREAD_NAME_LENGTH, "sipUDPCli%u", port);
    rc = svcEndpRecvThrCreate(threadID, pUdpEp, (THR_FUNC_PTR)udpClientEndpointListenPThread, thrName);

    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not start UDP endpoint receive thread.");
        udpClientEndpointDelete(pUdpEp);
        return NULL;
    }

    return pUdpEp;
}

/*******************************************************************************
 *
 * svcServNodeSrvEpCreate - create a new server endpoint
 *
 * This routine is used to create a server endpoint on the specified port.
 *
 * RETURNS: new create enpdoint if successfully create, NULL otherwise
 */

LOCAL ENDP_NODE* svcServNodeSrvEpCreate(SRVC_NODE* pSn, uint16_t port, ENDP_TYPE epType)
{
    SOMEIP_SVC* pSvc;
    ENDP_NODE* pEpn;
    TCP_SRV_EPOINT* pTcpEp;
    UDP_SRV_EPOINT* pUdpEp;

    pSvc = pSn->pSvc;

    pEpn = calloc(1, sizeof(ENDP_NODE));
    if (NULL == pEpn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc server endpoint.");
        return NULL;
    }

    pEpn->cnt = 0;
    pEpn->port = port;
    pEpn->type = epType;

    if (ENDP_TCP == epType) {
        pTcpEp = svcTcpSrvEpCreate(pSn, port, &pEpn->threadID);
        if (NULL == pTcpEp) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create TCP server endpoint.");
            free(pEpn);
            return NULL;
        }
        pEpn->pEP = pTcpEp;
        pEpn->lAddr = pTcpEp->lAddr;
    } else if (ENDP_UDP == epType) {
        pUdpEp = svcUdpSrvEpCreate(pSn, port, &pEpn->threadID);
        if (NULL == pUdpEp) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create UDP server endpoint.");
            free(pEpn);
            return NULL;
        }
        pEpn->pEP = pUdpEp;
        pEpn->lAddr = pUdpEp->lAddr;
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create such a server endpoint type [%d].", epType);
        free(pEpn);
        return NULL;
    }

    SLIST_INSERT_HEAD(&(pSvc->servEPLst), pEpn, node);

    return pEpn;
}

/*******************************************************************************
 *
 * svcServNodeClntEpCreate - create a new client endpoint
 *
 * This routine is used to create a client endpoint on the specified port.
 *
 * RETURNS: new create enpdoint if successfully create, NULL otherwise
 */

LOCAL ENDP_NODE* svcServNodeClntEpCreate(SRVC_NODE* pSn, uint16_t port, ADDR_INFO* pSrvAddr, ENDP_TYPE epType)
{
    SOMEIP_SVC* pSvc;
    ENDP_NODE* pEpn;
    LCL_CLNT_EPOINT* pLclEp;
    UDP_CLNT_EPOINT* pUdpEp;
    TCP_CLNT_EPOINT* pTcpEp;
    uint16_t cPort;
    STATUS rc;

    pSvc = pSn->pSvc;

    pEpn = calloc(1, sizeof(ENDP_NODE));
    if (NULL == pEpn) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not malloc client endpoint.");
        return NULL;
    }

    pEpn->cnt = 0;
    pEpn->type = epType;

    if (ENDP_LOCAL == epType) {
        pLclEp = svcLclClntEpCreate(pSn, port);
        if (NULL == pLclEp) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create Local client endpoint port [%d].", port);
            free(pEpn);
            return NULL;
        }
        pEpn->lAddr = *pSrvAddr;
        pEpn->pEP = pLclEp;
        pEpn->port = pSn->clntId;
    } else if (ENDP_TCP == epType) {
        rc = svcGetClientPort(pSvc, pSn->serv, pSn->inst, TRUE, &cPort);
        if (ERROR == rc) {
            cPort = 0;
        }
        pTcpEp = svcTcpClntEpCreate(pSn, port, cPort, pSrvAddr, &pEpn->threadID);
        if (NULL == pTcpEp) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create TCP client endpoint.");
            free(pEpn);
            return NULL;
        }
        (void)svcAllocClntPort(pSvc, pSn->serv, pSn->inst, TRUE, pTcpEp->lPort);
        pEpn->pEP = pTcpEp;
        pEpn->lAddr = pTcpEp->lAddr;
        pEpn->port = pTcpEp->lPort;
    } else if (ENDP_UDP == epType) {
        rc = svcGetClientPort(pSvc, pSn->serv, pSn->inst, FALSE, &cPort);
        if (ERROR == rc) {
            cPort = 0;
        }
        pUdpEp = svcUdpClntEpCreate(pSn, port, cPort, pSrvAddr, &pEpn->threadID);
        if (NULL == pUdpEp) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create UDP client endpoint.");
            free(pEpn);
            return NULL;
        }
        (void)svcAllocClntPort(pSvc, pSn->serv, pSn->inst, FALSE, pUdpEp->lPort);
        pEpn->pEP = pUdpEp;
        pEpn->lAddr = pUdpEp->lAddr;
        pEpn->port = pUdpEp->lPort;
    }
#if SOMEIP_USE_RM_COM /* proxy endpoints only for com via RM */
    else if (ENDP_PROXY == epType) {
        pEpn->lAddr = *pSrvAddr;
        pEpn->port = port;
    }
#endif
    else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create such a client endpoint type [%d].", epType);
        free(pEpn);
        return NULL;
    }

    SLIST_INSERT_HEAD(&(pSvc->clntEPLst), pEpn, node);

    return pEpn;
}

/*******************************************************************************
 *
 * svcServNodeSrvEpAttach - attach server endpoint to service node
 *
 * This routine is used to attach server endpoint to service node.
 *
 * RETURNS: STATUS
 * ERROR - cannot create server endpoint
 * OK- operation succeeded
 */

STATUS svcServNodeSrvEpAttach(SRVC_NODE* pSn)
{
    SOMEIP_SVC* pSvc;
    SOMEIP_SERVICE* pSrvCfg;
    uint16_t port = PORT_INVALID;
    ENDP_NODE* pEpn;
    ENDP_TYPE epType;

    pSvc = pSn->pSvc;
    pSrvCfg = pSn->pCfg;

    if (pSrvCfg->relPort != 0) {
        epType = ENDP_TCP;
        port = pSrvCfg->relPort;
    } else if (pSrvCfg->unrelPort != 0) {
        epType = ENDP_UDP;
        port = pSrvCfg->unrelPort;
    } else {
        epType = ENDP_LOCAL;
    }

    if (port == PORT_INVALID) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Service [0x%04X:0x%04X] is missing port configuration", pSn->serv, pSn->inst);
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Using only local communication");
        return OK;
    }

    /* first check if endpoint is already created, then just attach */

    pEpn = svcFindEndp(&pSvc->servEPLst, port, epType);

    if (pEpn != NULL) /* endpoint exists, use it */
    {
        pSn->pEpn = pEpn;
        pEpn->cnt++;
        return OK;
    }

    pEpn = svcServNodeSrvEpCreate(pSn, port, epType);
    if (NULL == pEpn) {
        SOMEIP_LOG(SOMEIP_LOG_INFO,
            "Could not create server endpoint for service "
            "[0x%04X:0x%04X] port [%d] type [%s]",
            pSn->serv,
            pSn->inst,
            port,
            someipGetEpType(epType));
        return ERROR;
    }

    pSn->pEpn = pEpn;
    pEpn->cnt++;

    return OK;
}

/*******************************************************************************
 *
 * svcServNodeSrvEpDettach - dettach server endpoint from service node
 *
 * This routine is used to detach endpoint node and remove the server endpoint if
 * needed
 *
 * RETURNS: STATUS
 * OK - operation succeeded
 */

STATUS svcServNodeSrvEpDettach(SRVC_NODE* pSn)
{
    SOMEIP_SVC* pSvc;
    ENDP_NODE* pEpn;

    pSvc = pSn->pSvc;
    pEpn = pSn->pEpn;

    if (NULL == pEpn) /* no network endpoint configured */
    {
        return OK;
    }

    if (0 < pEpn->cnt) {
        pEpn->cnt--;
    }
    if (0 < pEpn->cnt) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Endpoint still used by other [%d] services", pEpn->cnt);
        return OK;
    }

    if (ENDP_UDP == pEpn->type) {
        udpServerEndpointStop((UDP_SRV_EPOINT*)pEpn->pEP);
        int ret = pthread_join(pEpn->threadID, NULL);
        if (ret != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "service EP dettach: error udp server end point join. Error: [%d]", ret);
        }
        udpServerEndpointDelete((UDP_SRV_EPOINT*)pEpn->pEP);
    } else if (ENDP_TCP == pEpn->type) {
        tcpServerEndpointStop((TCP_SRV_EPOINT*)pEpn->pEP);
        if (pthread_join(pEpn->threadID, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "service EP dettach: error tcp server end point join");
        }
        tcpServerEndpointDelete((TCP_SRV_EPOINT*)pEpn->pEP);
    }

    if (!SLIST_EMPTY(&(pSvc->servEPLst))) {
        SLIST_REMOVE(&(pSvc->servEPLst), pEpn, endpNode, node);
    }

    return OK;
}

/*******************************************************************************
 *
 * svcServNodeClntEpAttach - attach client endpoint to service node
 *
 * This routine is used to attach client endpoint to service node.
 *
 * RETURNS: STATUS
 * ERROR - cannot create client endpoint
 * OK- operation succeeded
 */

STATUS svcServNodeClntEpAttach(SRVC_NODE* pSn, ADDR_INFO* pSrvAddr, CLIENT clnt, ENDP_TYPE epType)
{
    SOMEIP_SVC* pSvc;
    uint16_t port = PORT_INVALID;
    ENDP_NODE* pEpn;

    pSvc = pSn->pSvc;

    if (epType == ENDP_LOCAL) {
        port = clnt;
    } else {
        port = htons(((struct sockaddr_in*)(&pSrvAddr->addr))->sin_port);
    }

    /* first check if endpoint is already created, then just attach */

    pEpn = svcFindEndp(&pSvc->clntEPLst, port, epType);
    if (pEpn != NULL) /* endpoint exists, use it */
    {
        pSn->pEpn = pEpn;
        pEpn->cnt++;
        return OK;
    }

    pEpn = svcServNodeClntEpCreate(pSn, port, pSrvAddr, epType);
    if (NULL == pEpn) {
        SOMEIP_LOG(SOMEIP_LOG_INFO,
            "Could not create client endpoint for service "
            "[0x%04X:0x%04X] port [%d] type [%s]",
            pSn->serv,
            pSn->inst,
            port,
            someipGetEpType(epType));
        return ERROR;
    }

    pSn->pEpn = pEpn;
    pEpn->cnt++;

    return OK;
}

/*******************************************************************************
 *
 * svcServNodeClntEpDettach - dettach client endpoint from service node
 *
 * This routine is used to detach endpoint node and remove the client endpoint if
 * needed
 *
 * RETURNS: STATUS
 * OK - operation succeeded
 */

STATUS svcServNodeClntEpDettach(SRVC_NODE* pSn)
{
    SOMEIP_SVC* pSvc;
    ENDP_NODE* pEpn;

    pSvc = pSn->pSvc;
    pEpn = pSn->pEpn;

    if (NULL == pEpn) /* no network endpoint configured */
    {
        return OK;
    }
    if (0 < pEpn->cnt) {
        pEpn->cnt--;
    }
    if (0 < pEpn->cnt) {
        SOMEIP_LOG(SOMEIP_LOG_INFO, "Endpoint still used by other [%d] services", pEpn->cnt);
        return OK;
    }

    if (ENDP_UDP == pEpn->type) {
        udpClientEndpointStop((UDP_CLNT_EPOINT*)pEpn->pEP);
        if (pthread_join(pEpn->threadID, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "client EP dettach: error udp client end point join");
        }
        svcFreeClntPort(pSvc, FALSE, ((UDP_CLNT_EPOINT*)pEpn->pEP)->lPort);
        udpClientEndpointDelete((UDP_CLNT_EPOINT*)pEpn->pEP);
    } else if (ENDP_TCP == pEpn->type) {
        tcpClientEndpointStop((TCP_CLNT_EPOINT*)pEpn->pEP);
        if (pthread_join(pEpn->threadID, NULL) != 0) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "client EP dettach: error tcp client end point join");
        }
        svcFreeClntPort(pSvc, TRUE, ((TCP_CLNT_EPOINT*)pEpn->pEP)->lPort);
        tcpClientEndpointDelete((TCP_CLNT_EPOINT*)pEpn->pEP);
    }
    if (!SLIST_EMPTY(&(pSvc->servEPLst))) {
        SLIST_REMOVE(&(pSvc->servEPLst), pEpn, endpNode, node);
    }

    return OK;
}

/*******************************************************************************
 *
 * svcUsedPortFind - find used port
 *
 * This routine is used to find the port node in the used ports list.
 *
 * RETURNS: pointer to the used port if found, NULL otherwise.
 */

LOCAL SA_USED_PORT_NODE* svcUsedPortFind(SOMEIP_SVC* pSvc, BOOL rel, uint16_t port)
{
    SA_USED_PORT_NODE* pClntPortN = NULL;

    SLIST_FOREACH(pClntPortN, &pSvc->usedPortList, node)
    {
        if ((pClntPortN->info.port == port) && (pClntPortN->info.rel == rel)) {
            return pClntPortN;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcAllocClntPort - allocate client port
 *
 * This routine is used to allocate client port.
 *
 * RETURNS: pointer to the client port node if allocated, NULL otherwise.
 */

LOCAL SA_USED_PORT_NODE* svcAllocClntPort(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, BOOL rel, uint16_t port)
{
    SA_USED_PORT_NODE* pUsedPortN;

    pUsedPortN = calloc(1, sizeof(SA_USED_PORT_NODE));
    if (NULL == pUsedPortN) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not alloc used client node [0x%04X:0x%04X:%d]", serv, inst, rel);
    } else {
        pUsedPortN->info.serv = serv;
        pUsedPortN->info.inst = inst;
        pUsedPortN->info.port = port;
        pUsedPortN->info.rel = rel;
        SLIST_INSERT_HEAD(&pSvc->usedPortList, pUsedPortN, node);
    }
    return pUsedPortN;
}

/*******************************************************************************
 *
 * svcFreeClntPort - free client port
 *
 * This routine is used to free client port for later usage.
 *
 * RETURNS: N/A
 */

LOCAL void svcFreeClntPort(SOMEIP_SVC* pSvc, BOOL rel, uint16_t port)
{
    SA_USED_PORT_NODE* pUsedPortN;

    pUsedPortN = svcUsedPortFind(pSvc, rel, port);
    if (NULL != pUsedPortN) {
        SLIST_REMOVE(&pSvc->usedPortList, pUsedPortN, saUsedPortNode, node);
        free(pUsedPortN);
    }
}

/*******************************************************************************
 *
 * svcGetClientPort - get one client port
 *
 * This routine is used to get existing or new client port.
 *
 * RETURNS: STATUS
 * ERROR - configuration error or can not allocated port
 * OK - operation succeeded
 */

LOCAL STATUS svcGetClientPort(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, BOOL rel, uint16_t* pPort)
{
    SOMEIP_CLIENT* pClntCfg = NULL;
    uint32_t i;
    uint32_t noPort;
    uint16_t cPort;
    SOMEIP_PORT* pCfgPort;
    SA_USED_PORT_NODE* pClntPortN;

    pClntCfg = someipCfgFindClient(&pSvc->cfg, serv, inst);
    if (NULL == pClntCfg) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Client configuration not found [0x%04X:0x%04X]", serv, inst);
        return ERROR;
    }

    if ((rel && (pClntCfg->nrReliable == 0)) || (!rel && (pClntCfg->nrUnreliable == 0))) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "Client configuration port missing on [0x%04X:0x%04X]"
            "reliable [%d]",
            serv,
            inst,
            rel);
        return ERROR;
    }

    if (rel) {
        noPort = (uint16_t)pClntCfg->nrReliable;
        pCfgPort = pClntCfg->pReliable;
    } else {
        noPort = (uint16_t)pClntCfg->nrUnreliable;
        pCfgPort = pClntCfg->pUnreliable;
    }

    cPort = PORT_INVALID;
    for (i = 0; i < noPort; i++) /* search for the first unsed client port */
    {
        pClntPortN = svcUsedPortFind(pSvc, rel, pCfgPort[i].port);
        if (NULL == pClntPortN) {
            cPort = pCfgPort[i].port;
            break;
        }
    }

    if (PORT_INVALID == cPort) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "No available client port [0x%04X:0x%04X] reliable [%d]", serv, inst, rel);
        return ERROR;
    }

    *pPort = cPort;

    return OK;
}

/*******************************************************************************
 *
 * svcSessionTxInc - increment transmitted session id
 *
 * This is routine is used to update the session id needed after a successfully
 * sent message.
 *
 * RETURNS: N/A
 */

void svcSessionTxInc(SRVC_NODE* pSn)
{
    pSn->session++;
    if (pSn->session == SOMEIP_SESSION_NA) /* PRS_SOMEIP_00521 */
    {
        pSn->session = SOMEIP_SESSION_ID_INIT;
    }
}

/*******************************************************************************
 *
 * svcTcpAcceptCbk - client accepted callback handler
 *
 * This routine is used to notify new client event.
 *
 * RETURNS: N/A
 */

LOCAL void svcTcpAcceptCbk(TCP_RMT_EP_NODE* pRmtEpN)
{
    struct sockaddr_in* pSockAddr;

    pSockAddr = (struct sockaddr_in*)&pRmtEpN->info.rAddr.addr;

    SOMEIP_LOG(SOMEIP_LOG_DEBUG,
        "New client [%s:%d] accepted on sock [%d]",
        inet_ntoa(pSockAddr->sin_addr),
        pRmtEpN->info.rPort,
        pRmtEpN->info.sockFd);
}

/*******************************************************************************
 *
 * svcTcpSrvRcvCbk - TCP server endpoint receive callback
 *
 * This is routine is call when a message is received on TCP server endpoint.
 *
 * RETURNS: N/A
 */

LOCAL void svcTcpSrvRcvCbk(TCP_RMT_EP_NODE* pRmtEpN, uint8_t* pBuf, int len)
{
    SOMEIP_SVC* pSvc;
    SRVC_NODE* pSn;
    SERVICE serv;
    METHOD meth;
    SOMEIP_MESSAGE* pRcvMsg;
    SOMEIP_PAYLOAD* pPld;
    BOOL rc;
    TCP_SRV_EPOINT* pSrvEp = pRmtEpN->info.pSrvEp;

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "svcTcpSrvRcvCbk - Server callback BEGIN.");

    pSvc = (SOMEIP_SVC*)pSrvEp->pItsApp;

    /* validate and decode received message */

    if (len < SOMEIP_HEADER_SIZE) {
        return;
    }

    /* discard non SOME/IP-SD messages */

    serv = ReadUint16BigEndian(pBuf, SOMEIP_SERVICE_POS_MIN);
    meth = ReadUint16BigEndian(pBuf, SOMEIP_METHOD_POS_MIN);
    (void)meth;

    pSn = svcFindServiceByEp(pSvc, serv, pSrvEp);
    if (pSn == NULL) {
        return;
    }

    pPld = someipPayloadNew(&pBuf[SOMEIP_PAYLOAD_POS], len - SOMEIP_PAYLOAD_POS);
    if (pPld == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not create request payload!");
        return;
    }
    pRcvMsg = someipCreateRecvMsg(pBuf, len);
    if (pRcvMsg == NULL) {
        someipPayloadDelete(pPld);
        return;
    }
    rc = TRUE;
    pRcvMsg->pPld = pPld;
    pRcvMsg->reliable = TRUE;
    rc = rc && someipMessageHeaderDeserial(pRcvMsg);
    pRcvMsg->pHdr->instance = pSn->inst;

    if (!rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Header deserialization error.");
        someipPayloadDelete(pPld);
        someipMessageDelete(pRcvMsg, RCV_MSG);
        return;
    }

    if (OK != svcRemClntSave(pSn, pRcvMsg->pHdr->client, NULL, 0, pRmtEpN)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not save remote client!");
        someipPayloadDelete(pPld);
        someipMessageDelete(pRcvMsg, RCV_MSG);
        return;
    }

    pSvc->pCbkMsg(pSn, pRcvMsg);
    someipPayloadDelete(pPld);
    someipMessageDelete(pRcvMsg, RCV_MSG);
}

/*******************************************************************************
 *
 * svcUdpSrvRcvCbk - UDP server endpoint receive callback
 *
 * This is routine is call when a message is received on UDP server endpoint.
 *
 * RETURNS: N/A
 */

LOCAL void svcUdpSrvRcvCbk(UDP_SRV_EPOINT* pSrvEp, uint8_t* pBuf, int len)
{
    SOMEIP_SVC* pSvc;
    SRVC_NODE* pSn;
    SERVICE serv;
    METHOD meth;
    SOMEIP_MESSAGE* pRcvMsg;
    SOMEIP_PAYLOAD* pPld;
    BOOL rc;
    STATUS ret = OK;

    pSvc = (SOMEIP_SVC*)pSrvEp->pItsApp;

    /* validate and decode received message */

    if (len < SOMEIP_HEADER_SIZE) {
        return;
    }

    /* discard non SOME/IP-SD messages */

    serv = ReadUint16BigEndian(pBuf, SOMEIP_SERVICE_POS_MIN);
    meth = ReadUint16BigEndian(pBuf, SOMEIP_METHOD_POS_MIN);
    (void)meth;

    pSn = svcFindServiceByEp(pSvc, serv, pSrvEp);
    if (pSn == NULL) {
        return;
    }

    pPld = someipPayloadNew(&pBuf[SOMEIP_PAYLOAD_POS], len - SOMEIP_PAYLOAD_POS);
    if (pPld == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not create request payload!");
        return;
    }

    pRcvMsg = someipCreateRecvMsg(pBuf, len);
    if (pRcvMsg == NULL) {
        someipPayloadDelete(pPld);
        return;
    }
    rc = TRUE;
    pRcvMsg->pPld = pPld;
    pRcvMsg->reliable = FALSE;
    rc = rc && someipMessageHeaderDeserial(pRcvMsg);
    pRcvMsg->pHdr->instance = pSn->inst;

    if (!rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Header deserialization error.");
        someipPayloadDelete(pPld);
        someipMessageDelete(pRcvMsg, RCV_MSG);
        return;
    }

    /* packet ok, save client: id + endpoint */

    if (OK != svcRemClntSave(pSn, pRcvMsg->pHdr->client, &pSrvEp->fromAddr, pSrvEp->fromPort, NULL)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not save remote client!");
        someipPayloadDelete(pPld);
        someipMessageDelete(pRcvMsg, RCV_MSG);
        return;
    }

    if (SOMEIP_MSG_IS_TP(pRcvMsg)) {
        ret = svcTpRxMsgProc(pSvc, pRcvMsg);
        if (ret != OK) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not process received TP message!");
            someipPayloadDelete(pPld);
            someipMessageDelete(pRcvMsg, RCV_MSG);
            return;
        }
    }

    if (!SOMEIP_MSG_IS_TP(pRcvMsg)) {
        pSvc->pCbkMsg(pSn, pRcvMsg);
    }

    someipPayloadDelete(pPld);
    someipMessageDelete(pRcvMsg, RCV_MSG);
}

/*******************************************************************************
 *
 * svcTcpClntRcvCbk - TCP client endpoint receive callback
 *
 * This is routine is call when a message is received on TCP client endpoint.
 *
 * RETURNS: N/A
 */

LOCAL void svcTcpClntRcvCbk(TCP_CLNT_EPOINT* pClntEp, uint8_t* pData, int len)
{
    SOMEIP_SVC* pSvc;
    SRVC_NODE* pSn;
    SERVICE serv;
    METHOD meth;
    uint8_t* pBuf;
    SOMEIP_MESSAGE* pRcvMsg;
    SOMEIP_PAYLOAD* pPld;
    BOOL rc = TRUE;

    pSvc = (SOMEIP_SVC*)pClntEp->pItsApp;
    pBuf = (uint8_t*)pData;

    /* validate and decode received message */

    if (len < SOMEIP_HEADER_SIZE) {
        return;
    }

    /* discard non SOME/IP-SD messages */

    serv = ReadUint16BigEndian(pBuf, SOMEIP_SERVICE_POS_MIN);
    meth = ReadUint16BigEndian(pBuf, SOMEIP_METHOD_POS_MIN);
    (void)meth;

    pSn = svcFindServiceByEp(pSvc, serv, pClntEp);
    if (pSn == NULL) {
        return;
    }

    pPld = someipPayloadNew(&pBuf[SOMEIP_PAYLOAD_POS], len - SOMEIP_PAYLOAD_POS);
    if (pPld == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not create request payload!");
        return;
    }

    pRcvMsg = someipCreateRecvMsg(pData, len);
    if (pRcvMsg == NULL) {
        someipPayloadDelete(pPld);
        return;
    }

    pRcvMsg->pPld = pPld;
    pRcvMsg->reliable = TRUE;
    rc = rc && someipMessageHeaderDeserial(pRcvMsg);
    pRcvMsg->pHdr->instance = pSn->inst;

    if (!rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Header deserialization error.");
        someipPayloadDelete(pPld);
        someipMessageDelete(pRcvMsg, RCV_MSG);
        return;
    }

    pSvc->pCbkMsg(pSn, pRcvMsg);

    someipPayloadDelete(pPld);
    someipMessageDelete(pRcvMsg, RCV_MSG);
}

/*******************************************************************************
 *
 * svcUdpClntRcvCbk - UDP client endpoint receive callback
 *
 * This is routine is call when a message is received on UDP client endpoint.
 *
 * RETURNS: N/A
 */

LOCAL void svcUdpClntRcvCbk(UDP_CLNT_EPOINT* pClntEp, uint8_t* pData, int len)
{
    SOMEIP_SVC* pSvc;
    SRVC_NODE* pSn;
    SERVICE serv;
    METHOD meth;
    uint8_t* pBuf;
    SOMEIP_MESSAGE* pRcvMsg;
    SOMEIP_PAYLOAD* pPld;
    BOOL rc = TRUE;
    STATUS ret = OK;

    pSvc = (SOMEIP_SVC*)pClntEp->pItsApp;
    pBuf = (uint8_t*)pData;

    /* validate and decode received message */

    if (len < SOMEIP_HEADER_SIZE) {
        return;
    }

    /* discard non SOME/IP-SD messages */

    serv = ReadUint16BigEndian(pBuf, SOMEIP_SERVICE_POS_MIN);
    meth = ReadUint16BigEndian(pBuf, SOMEIP_METHOD_POS_MIN);
    (void)meth;

    pSn = svcFindServiceByEp(pSvc, serv, pClntEp);
    if (pSn == NULL) {
        return;
    }

    pPld = someipPayloadNew(&pBuf[SOMEIP_PAYLOAD_POS], len - SOMEIP_PAYLOAD_POS);
    if (pPld == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Can not create request payload!");
        return;
    }

    pRcvMsg = someipCreateRecvMsg(pData, len);
    if (pRcvMsg == NULL) {
        someipPayloadDelete(pPld);
        return;
    }
    pRcvMsg->pPld = pPld;
    pRcvMsg->reliable = FALSE;
    rc = rc && someipMessageHeaderDeserial(pRcvMsg);
    pRcvMsg->pHdr->instance = pSn->inst;

    if (!rc) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Header deserialization error.");
        return;
    }

    if (SOMEIP_MSG_IS_TP(pRcvMsg)) {
        ret = svcTpRxMsgProc(pSn->pSvc, pRcvMsg);
        if (ret != OK) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Can not process received TP message!");
            someipPayloadDelete(pPld);
            someipMessageDelete(pRcvMsg, RCV_MSG);
            return;
        }
    }

    if (!SOMEIP_MSG_IS_TP(pRcvMsg)) {
        pSvc->pCbkMsg(pSn, pRcvMsg);
    }

    someipPayloadDelete(pPld);
    someipMessageDelete(pRcvMsg, RCV_MSG);
}

/*******************************************************************************
 *
 * svcSendOnEndpoint - send message on endpoint
 *
 * This is used to send the passed already built message over its coresponding
 * endpoint.
 *
 * RETURNS: OK if operation succeeds, ERROR if endpoint not found or can not
 * send on endpoint.
 */

LOCAL STATUS svcSendOnEndpoint(SOMEIP_MESSAGE* pMsg)
{
    SRVC_NODE* pSrvNode;
    STATUS rc = OK;

    pSrvNode = pMsg->pParent;

    if (SRV_OFFER == pSrvNode->srvType) {
        rc = udpServerEndpointSend(pSrvNode->pEpn->pEP, pMsg->pSer->pData, pMsg->pSer->pos);
    } else {
        rc = udpClientEndpointSend(pSrvNode->pEpn->pEP, pMsg->pSer->pData, pMsg->pSer->pos);
    }

    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not send on endpoint.");
    }

    return rc;
}

/*******************************************************************************
 *
 * svcTpRxOnMessage - TP receive message callback
 *
 * Find and invoke message callback.
 *
 * RETURNS:
 */

LOCAL STATUS svcTpRxOnMessage(SOMEIP_SVC* pSvc, SERV_APP_TP_RX_BUF* pTpRxBuf)
{
    SRVC_NODE* pSn;
    SOMEIP_HEADER* pHdr;

    pHdr = pTpRxBuf->pMsg->pHdr;
    pSn = svcFindService(pSvc, pHdr->service, pHdr->instance, SRV_ANY);

    if (pSn != NULL) {
        pSvc->pCbkMsg(pSn, pTpRxBuf->pMsg);
    }

    return OK;
}

/*******************************************************************************
 *
 * svcTpTxTmrHnd - TP send timer handler
 *
 * This is the TP send timer handler, it is called each time a segment needs to
 * be sent over the network.
 *
 * RETURNS: N/A
 */

LOCAL void svcTpTxTmrHnd(SOMEIP_TIMER* pTmr, void* arg)
{
    SOMEIP_MESSAGE_TP* pMsgTp;
    SOMEIP_MESSAGE* pMsg;
    SOMEIP_PAYLOAD* pPld;
    STATUS rc;
    TP_HEADER tpHdr; /* offset + more */
    TP_OFFSET offset;
    TP_MORE more;
    uint32_t pldSz; /* current pld size */
    SRVC_NODE* pSn;
    SOMEIP_SVC* pSvc;

    (void)pTmr;

    pMsgTp = (SOMEIP_MESSAGE_TP*)arg;
    pMsg = pMsgTp->pMsgSeg; /* segment message to be sent on network */
    pPld = pMsgTp->pPld; /* original payload */

    if ((pMsgTp->pPld->size - pMsgTp->pos) > pMsgTp->segPldMaxSize) {
        pldSz = pMsgTp->segPldMaxSize;
        more = SOMEIP_TP_FLAG_MORE_SEG_ON;
    } else {
        pldSz = pMsgTp->pPld->size - pMsgTp->pos;
        more = SOMEIP_TP_FLAG_MORE_SEG_OFF;
    }

    offset = pMsgTp->pos / SOMEIP_TP_ALIGN_WORD_SIZE;
    tpHdr = (uint32_t)((offset << SOMEIP_TP_OFFSET_POS) | more);

    pMsg->pHdr->length = SOMEIP_HEADER_SIZE + SOMEIP_TP_HDR_LEN + pldSz;

    pMsg->pSer->pReset(pMsg->pSer);
    (void)someipMessageHeaderSerial(pMsg);
    (void)pMsg->pSer->pSer32(pMsg->pSer, &tpHdr, 1, FALSE);
    (void)pMsg->pSer->pSerStr(pMsg->pSer, &pPld->pData[pMsgTp->pos], pldSz);

    rc = svcSendOnEndpoint(pMsg);
    if (rc == OK) {
        pMsgTp->segCnt++;
        pMsgTp->pos += pldSz;
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create send on endpoing");
    }

    if (more == SOMEIP_TP_FLAG_MORE_SEG_ON) /* send next segment */
    {
        (void)someipMsgTpTxNext(pMsgTp, pMsgTp->segDel);
    } else {
        if (rc == OK) {
            someipMsgTpTxStop(pMsgTp);
            pSn = pMsg->pParent;
            pSvc = pSn->pSvc;
            if (pSvc->bSesHnd) /* PRS_SOMEIP_00934 */
            {
                svcSessionTxInc(pSn);
            }
        }
    }
}

/*******************************************************************************
 *
 * svcTpTxStart - start sending TP segments
 *
 * This is routine is used to start sending the segments of a TP message. It
 * creates a TP message with an assigned timer to be able to send with delay
 * between 2 segments (initial delay is also possible).
 *
 * RETURNS: OK if TP message sending started successfully, ERROR if TP message
 * can not be created or can not start transmission timing.
 */

STATUS svcTpTxStart(SOMEIP_SVC* pSvc, SRVC_NODE* pSn, SOMEIP_MESSAGE* pMsgTx)
{
    SOMEIP_MESSAGE_TP* pMsgTp;
    STATUS rc;

    (void)pSvc;

    pMsgTp = someipMsgTpTxCreate(pMsgTx);
    if (pMsgTp == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create SOME/IP-TP for TX");
        return ERROR;
    }
    pMsgTp->pMsgSeg->pParent = pSn;

    /* parameters can be given by config */

    pMsgTp->initDel = SOMEIP_TP_TX_INIT_DELAY_DEF;
    pMsgTp->segDel = SOMEIP_TP_TX_SEG_DELAY_DEF;
    pMsgTp->segPldMaxSize = SOMEIP_TP_MAX_SEG_PLD_SIZE;

    /* start sending thread */

    rc = someipMsgTpTxStart(pMsgTp, svcTpTxTmrHnd);
    if (rc != OK) {
        someipMsgTpDelete(pMsgTp);
    }

    return rc;
}

/*******************************************************************************
 *
 * svcTpRxBufInit - initialize TP rx buffers
 *
 * This is routine is used to initialize TP rx buffers
 *
 * RETURNS: OK if TP rx buffers are successfully initialized, ERROR if memory can
 * not be allocated.
 */

LOCAL STATUS svcTpRxBufInit(SOMEIP_SVC* pSvc)
{
    STATUS rc = OK;
    SOMEIP_PAYLOAD* pPld;
    SERV_APP_TP_RX_BUF* pTpRxMsg;

    uint32_t i;

    for (i = 0; i < SOMEIP_TP_RX_BUF_SIZE; i++) {
        pTpRxMsg = &pSvc->tpRxBuf[i];
        pPld = someipPayloadNew(NULL, SOMEIP_MAX_UDP_TP_MSG_SIZE);
        if (pPld == NULL) {
            rc = ERROR;
            break;
        }
        pTpRxMsg->pMsg = someipCreateRecvMsg(pPld->pData, pPld->size);
        if (pTpRxMsg->pMsg == NULL) {
            someipPayloadDelete(pPld);
            rc = ERROR;
            break;
        }
        pTpRxMsg->pMsg->pPld = pPld;
        svcTpRxBufSetEmpty(pSvc, pTpRxMsg);
    }

    if (rc != OK) {
        svcTpRxBufDelete(pSvc);
    }

    return rc;
}

/*******************************************************************************
*
* svcTpRxBufDelete - delete TP rx buffers
*
* This is routine is used clear the TP rx buffers

* RETURNS: N/A
*/

LOCAL void svcTpRxBufDelete(SOMEIP_SVC* pSvc)
{
    uint32_t i;
    SOMEIP_PAYLOAD* pPld;
    SOMEIP_MESSAGE* pMsg;
    SERV_APP_TP_RX_BUF* pTpRxMsg;

    for (i = 0; i < SOMEIP_TP_RX_BUF_SIZE; i++) {
        pTpRxMsg = &pSvc->tpRxBuf[i];
        pMsg = pTpRxMsg->pMsg;
        if (pMsg != NULL) {
            pPld = pMsg->pPld;
            if (pPld != NULL) {
                someipPayloadDelete(pPld);
            }
            someipMessageDelete(pMsg, RCV_MSG);
        }
    }
}

/*******************************************************************************
 *
 * svcTpRxBufFind - find in progress or free rx buffer
 *
 * First find an empty buffer to be used.
 * Second search for a buffer already in use for this client.
 *
 * RETURNS: already in used buffer if found, or a free buffer if found, or NULL
 * if no buffer cand be used.
 */

LOCAL SERV_APP_TP_RX_BUF* svcTpRxBufFind(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx)
{
    uint32_t i;
    SERV_APP_TP_RX_BUF* pTpRxBufAct = NULL; /* in progress buffer */
    SERV_APP_TP_RX_BUF* pTpRxBufFree = NULL; /* free buffer */
    SOMEIP_HEADER* pBufHdr;
    SOMEIP_HEADER* pRxHdr;

    pRxHdr = pMsgRx->pHdr;
    for (i = 0; i < SOMEIP_TP_RX_BUF_SIZE; i++) {
        if ((pTpRxBufFree == NULL) && !pSvc->tpRxBuf[i].inUse) {
            pTpRxBufFree = &pSvc->tpRxBuf[i];
        }

        /* PRS_SOMEIP_00740 */

        pBufHdr = pSvc->tpRxBuf[i].pMsg->pHdr;
        if ((pBufHdr->service == pRxHdr->service) && (pBufHdr->method == pRxHdr->method)
            && (pBufHdr->client == pRxHdr->client)) {

            /* PRS_SOMEIP_00741 */

            if (pBufHdr->session < pRxHdr->session) {
                /* restart reassembly PRS_SOMEIP_00742 */
            }

            /* reassembly in progress or restarted */

            pTpRxBufAct = &pSvc->tpRxBuf[i];
            break;
        }
    }

    if (pTpRxBufAct != NULL) {
        return pTpRxBufAct;
    } else {
        return pTpRxBufFree;
    }
}

/*******************************************************************************
 *
 * svcTpRxBufSetEmpty - set TP rx buffer empty for later use
 *
 * In case of desegment error do buffer clean up and mark buffer as unused.
 *
 * RETURNS: N/A.
 */

LOCAL void svcTpRxBufSetEmpty(SOMEIP_SVC* pSvc, SERV_APP_TP_RX_BUF* pTpRxBuf)
{
    uint32_t i;

    (void)pSvc;

    /* initialize rx buffer meta data */

    for (i = 0; i < SOMEIP_TP_RX_TEMP_BUF_SIZE; i++) {
        pTpRxBuf->tmpBuf[i].start = SOMEIP_TP_RX_SEG_START_NA;
        pTpRxBuf->tmpBuf[i].len = SOMEIP_TP_RX_SEG_LEN_NA;
    }

    pTpRxBuf->posH = 0;
    pTpRxBuf->inUse = FALSE;
}

/*******************************************************************************
 *
 * svcTpRxBufUpdate - update rx buffers with the received message
 *
 * Consider the received segment message and update the corresponding rx buffer.
 *
 * RETURNS:
 */

LOCAL STATUS svcTpRxBufUpdate(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx, SERV_APP_TP_RX_BUF* pTpRxBuf)
{
    STATUS rc = OK;
    BOOL bRc;
    TP_HEADER tpHdr = 0;
    SOMEIP_SERIAL* pSerBuf;
    SOMEIP_SERIAL* pSerRx;
    TP_OFFSET offset;
    TP_MORE more;
    uint8_t* pSegPld;
    uint32_t segSize;
    uint32_t szH; /* highest reached payload size */

    pSerBuf = pTpRxBuf->pMsg->pSer;
    pSerRx = pMsgRx->pSer;
    if (!pTpRxBuf->inUse) /* rx started or restarted */
    {
        pTpRxBuf->inUse = TRUE;
        pTpRxBuf->pMsg->pSer->pReset(pSerBuf);
        memcpy(pTpRxBuf->pMsg->pHdr, pMsgRx->pHdr, sizeof(SOMEIP_HEADER));
        pTpRxBuf->pMsg->pHdr->pItsMsg = pTpRxBuf->pMsg;
        pTpRxBuf->pMsg->pHdr->length = SOMEIP_MSG_INIT_LEN;
        pTpRxBuf->pMsg->pPld->size = 0;
        pTpRxBuf->posH = 0; /* reset highest reached position */
        pTpRxBuf->szH = 0; /* reset highest reached size */
        pTpRxBuf->lastSegRx = FALSE; /* reset last segment received flag */
    }

    bRc = pSerRx->pDes32(pSerRx, &tpHdr, 1, FALSE); /* get TP header from seg */
    if (bRc) {
        offset = SOMEIP_MSG_TP_HDR_TO_OFFSET(tpHdr);
        more = SOMEIP_MSG_TP_HDR_TO_MORE(tpHdr);
        pTpRxBuf->lastSegRx |= (more == SOMEIP_TP_FLAG_MORE_SEG_OFF);
    } else {
        svcTpRxBufSetEmpty(pSvc, pTpRxBuf);
        return ERROR;
    }

    if (offset < pTpRxBuf->pMsg->sz) {
        /*
         * PRS_SOMEIP_00748
         * reassembly of reordered segments.
         * all segments are written into a buffer and 4 meta-data structures
         * (e.g. start and length) to store which data of the buffer is valid
         * are present.
         */

        pSerBuf->pos = offset;
        pSegPld = &pMsgRx->pData[SOMEIP_TP_PLD_POS];
        segSize = pMsgRx->pHdr->length - SOMEIP_HEADER_LEN - SOMEIP_TP_HDR_LEN;
        bRc = pSerBuf->pDesStr(pSerBuf, pSegPld, segSize);
        if (!bRc) /* segment deserialization failed */
        {
            svcTpRxBufSetEmpty(pSvc, pTpRxBuf);
            return ERROR;
        }
        szH = offset + segSize;
        if (szH > pTpRxBuf->szH) {
            pTpRxBuf->szH = pSerBuf->pos;
        }

        /* stored unordered segment */

        if (pTpRxBuf->posH >= offset) /* overwriting allowed */
        {
            pTpRxBuf->posH = pSerBuf->pos;
        } else {
            rc = svcTpRxBufSaveSeg(pTpRxBuf, offset, segSize);
            if (rc != OK) /* no more resource to store references */
            {
                svcTpRxBufSetEmpty(pSvc, pTpRxBuf);
                return ERROR;
            }
        }

        /* segment saved: validate saved segments */

        rc = svcTpRxBufReorder(pSvc, pMsgRx, pTpRxBuf);
    } else {
        rc = ERROR;
    }

    /*
     * invoke user callback only when last segment is received and all
     * segments have been validated
     */

    if ((rc == OK) && pTpRxBuf->lastSegRx && pTpRxBuf->posH == pTpRxBuf->szH) {
        pTpRxBuf->pMsg->len += pTpRxBuf->szH;
        pTpRxBuf->pMsg->pPld->size = pTpRxBuf->szH;
        rc = svcTpRxOnMessage(pSvc, pTpRxBuf);
        svcTpRxBufSetEmpty(pSvc, pTpRxBuf);
    }

    return rc;
}

/*******************************************************************************
 *
 * svcTpRxBufSaveSeg - update rx buffers with the received message
 *
 * Consider the received segment message and update the corresponding rx buffer.
 *
 * RETURNS:
 */

LOCAL STATUS svcTpRxBufSaveSeg(SERV_APP_TP_RX_BUF* pTpRxBuf, uint32_t start, uint32_t len)
{
    uint8_t seg;

    /* save segment if any resource available */

    for (seg = 0; seg < SOMEIP_TP_RX_TEMP_BUF_SIZE; seg++) {
        if ((pTpRxBuf->tmpBuf[seg].start == SOMEIP_TP_RX_SEG_START_NA)
            && (pTpRxBuf->tmpBuf[seg].len == SOMEIP_TP_RX_SEG_LEN_NA)) {
            pTpRxBuf->tmpBuf[seg].start = start;
            pTpRxBuf->tmpBuf[seg].len = len;
            return OK;
        }
    }
    return ERROR;
}

/*******************************************************************************
 *
 * svcTpRxBufReorder - update rx buffers with the received message
 *
 * Reorder saved segments:
 * - pass through all saved segments references (they are already written in the
 * RX message but they are not ordered yet.
 *
 * RETURNS:
 */

LOCAL STATUS svcTpRxBufReorder(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx, SERV_APP_TP_RX_BUF* pTpRxBuf)
{
    STATUS rc = OK;
    uint8_t seg;
    BOOL order = FALSE; /* still need to order */

    (void)pSvc;
    (void)pMsgRx;

    do {
        for (seg = 0; seg < SOMEIP_TP_RX_TEMP_BUF_SIZE; seg++) {
            if ((pTpRxBuf->tmpBuf[seg].start != SOMEIP_TP_RX_SEG_START_NA)
                && (pTpRxBuf->tmpBuf[seg].start < (int32_t)pTpRxBuf->posH)) {
                pTpRxBuf->posH = pTpRxBuf->tmpBuf[seg].start + pTpRxBuf->tmpBuf[seg].len;
                order = TRUE; /* restart from the beginning of the list */

                /* free resource for later use */

                pTpRxBuf->tmpBuf[seg].start = SOMEIP_TP_RX_SEG_START_NA;
                pTpRxBuf->tmpBuf[seg].len = SOMEIP_TP_RX_SEG_LEN_NA;

                break;
            }
        }
    } while (order);

    return rc;
}

/*******************************************************************************
 *
 * svcTpRxMsgProc - start sending TP segments
 *
 * This is routine is used to start sending the segments of a TP message. It
 * creates a TP message with an assigned timer to be able to send with delay
 * between 2 segments (initial delay is also possible).
 *
 * RETURNS: OK if TP message sending started successfully, ERROR if TP message
 * can not be created or can not start transmission timing.
 */

STATUS svcTpRxMsgProc(SOMEIP_SVC* pSvc, SOMEIP_MESSAGE* pMsgRx)
{
    STATUS rc = OK;
    SERV_APP_TP_RX_BUF* pTpRxBuf;

    pTpRxBuf = svcTpRxBufFind(pSvc, pMsgRx);
    if (pTpRxBuf == NULL) /* reject message if no buffer PRS_SOMEIP_00743 */
    {
        return ENOBUFS;
    }

    rc = svcTpRxBufUpdate(pSvc, pMsgRx, pTpRxBuf);

    return rc;
}

/*******************************************************************************
 *
 * svcSdGetEpAddr - get endpoint address pInfo
 *
 * This is routine is used to convert IPv4/IPv6 address to a common ADDR_INFO
 * format. It also provides the type of endpoint (local/TCP/UDP)
 *
 * RETURNS: STATUS
 * - OK - conversion done
 * - ERROR - unknown endpoint type or can not get address details
 */

STATUS svcSdGetEpAddr(SOMEIP_SVC* pSvc, OP_IPV4_6* pIpOp, ADDR_INFO* pAddr, ENDP_TYPE* pEpType)
{
    char address[INET6_ADDRSTRLEN];
    int socktype;

    if (pIpOp->type == SD_OP_IP4_ENDPOINT) {
        inet_ntop(AF_INET, &pIpOp->addr4_6.v4.s_addr, address, sizeof(address));
    } else if (pIpOp->type == SD_OP_IP6_ENDPOINT) {
        inet_ntop(AF_INET6, &pIpOp->addr4_6.v6.s6_addr, address, sizeof(address));
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Get endpoint address info: Invalid ENDP_TYPE");
        return ERROR;
    }

    if (strncmp(address, pSvc->cfg.pUnicast, strlen(address)) == 0) {
        *pEpType = ENDP_LOCAL;
        if (pIpOp->proto == SD_L4PROTO_TCP) {
            socktype = SOCK_STREAM;
        } else {
            socktype = SOCK_DGRAM;
        }
    } else if (pIpOp->proto == SD_L4PROTO_TCP) {
        *pEpType = ENDP_TCP;
        socktype = SOCK_STREAM;
    } else if (pIpOp->proto == SD_L4PROTO_UDP) {
        *pEpType = ENDP_UDP;
        socktype = SOCK_DGRAM;
    } else {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "IPV4 Endpoint issue, RM may have sent something wrong?");
        return ERROR;
    }

    /* process the new service discovery message */

    if (OK != someipGetAddrInfo(address, pIpOp->port, socktype, pAddr)) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for udp/tcp server endpoint.");
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * svcRemClntFind - find remote client endpoint
 *
 * This routine is used to find the remote client information of this service
 * based on the client id.
 *
 * RETURNS: STATUS
 * - OK - remote client found in list
 * - NULL - remote client not found
 */

LOCAL REM_CLNT_NODE* svcRemClntFind(SRVC_NODE* pSn, CLIENT clnt)
{
    REM_CLNT_NODE* pRcn = NULL;

    SLIST_FOREACH(pRcn, &pSn->remClnt, node)
    {
        if (pRcn->info.clnt == clnt) {
            return pRcn;
        }
    }
    return NULL;
}

/*******************************************************************************
 *
 * svcRemClntSave - save remote client endpoint
 *
 * This routine is used to save the client information for later use: client
 * id and endpoint details.
 * First check if the remote client already saved, then just update the info.
 * Otherwise create a new entry in the list.
 *
 * RETURNS: STATUS
 * - OK - save
 * - ERROR - unknown endpoint type or can not get address details
 */

LOCAL STATUS svcRemClntSave(SRVC_NODE* pSn, CLIENT clnt, ADDR_INFO* pAddr, uint16_t port, TCP_RMT_EP_NODE* pRmtEpN)
{
    REM_CLNT_NODE* pRemClnt;

    pRemClnt = svcRemClntFind(pSn, clnt);
    if (NULL == pRemClnt) {
        pRemClnt = calloc(1, sizeof(REM_CLNT_NODE));
        if (NULL == pRemClnt) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Failed to malloc remote client node");
            return ERROR;
        }
    }

    pRemClnt->info.clnt = clnt;
    if (NULL != pAddr) {
        pRemClnt->info.addr = *pAddr;
    } else {
        memset(&pRemClnt->info.addr, 0, sizeof(ADDR_INFO));
    }
    pRemClnt->info.port = port;
    pRemClnt->info.pRmtEpN = pRmtEpN;

    SLIST_INSERT_HEAD(&(pSn->remClnt), pRemClnt, node);

    return OK;
}

/*******************************************************************************
 *
 * svcRemClntGet - get remote client endpoint
 *
 * This routine is used to get the remote client information of this service
 * based on the client id.
 *
 * RETURNS: STATUS
 * - OK - remote client information found and returned
 * - NULL - remote client not found
 */

STATUS svcRemClntGet(SRVC_NODE* pSn, CLIENT clnt, REM_CLNT* pRemClnt)
{
    REM_CLNT_NODE* pRcn = NULL;

    pRcn = svcRemClntFind(pSn, clnt);
    if (NULL != pRcn) {
        memcpy(pRemClnt, &pRcn->info, sizeof(REM_CLNT));
        return OK;
    }

    return ERROR;
}

/*******************************************************************************
 *
 * svcFindServiceByClnt - find service node by client ID
 *
 * This routine is used to find a requested service in a list based on the
 * service, instance and client.
 *
 * RETURNS:
 * - SRVC_NODE *: found the node
 * - NULL: can not find the node
 */

SRVC_NODE* svcFindReqServiceByClnt(SOMEIP_SVC* pSvc, SERVICE serv, INSTANCE inst, CLIENT clnt)
{
    SRVC_NODE* pSNode = NULL;

    pthread_mutex_lock(&pSvc->srvLstMtx);
    SLIST_FOREACH(pSNode, &pSvc->srvLst, node)
    {
        if ((pSNode->srvType == SRV_FIND) && (pSNode->clntId == clnt) && (pSNode->serv == serv)
            && (pSNode->inst == inst)) {
            pthread_mutex_unlock(&pSvc->srvLstMtx);
            return pSNode;
        }
    }
    pthread_mutex_unlock(&pSvc->srvLstMtx);
    return pSNode;
}
