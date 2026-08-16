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
#include <string.h>
#include <assert.h>
#include <pthread.h>
#include <mqueue.h>
#include <sys/time.h>

#include <wrsomeip/routerManager.h>
#include <wrsomeip/serviceDiscovery.h>
#include <wrsomeip/serviceList.h>
#include <wrsomeip/someipSerial.h>
#include <wrsomeip/someipLogger.h>
#include <wrsomeip/someipUtil.h>

/* defines */

#define SOCK_ADDR_IN_PTR(sa) ((struct sockaddr_in*)(sa))
#define SOCK_ADDR_IN_ADDR(sa) SOCK_ADDR_IN_PTR(sa)->sin_addr
#define SOCK_ADDR_IN6_PTR(sa) ((struct sockaddr_in6*)(sa))
#define SOCK_ADDR_IN6_ADDR(sa) SOCK_ADDR_IN6_PTR(sa)->sin6_addr

#ifdef SOPEIP_SD_DBG_ON

#    define SOMEIP_DBG_INIT 0x00000001
#    define SOMEIP_DBG_OFFER 0x00000002
#    define SOMEIP_DBG_FIND 0x00000004
#    define SOMEIP_DBG_TIMER 0x00000008
#    define SOMEIP_DBG_MSG_TX 0x00000010
#    define SOMEIP_DBG_MSG_RX 0x00000020
#    define SOMEIP_DBG_INIT_PHASE 0x00000040
#    define SOMEIP_DBG_REPEAT_PHASE 0x00000080
#    define SOMEIP_DBG_MAIN_PHASE 0x00000100
#    define SOMEIP_DBG_ALL 0xffffffff
#    define SOMEIP_DBG_OFF 0x00000000

LOCAL uint32_t servDiscDbgMask = SOMEIP_DBG_INIT | SOMEIP_DBG_MSG_RX | SOMEIP_DBG_MSG_TX | SOMEIP_DBG_OFF;

#    define SOMEIP_DBG(mask, ...)                                 \
        if ((servDiscDbgMask & mask) != SOMEIP_DBG_OFF) {         \
            someip_logger_wrapper(SOMEIP_LOG_DEBUG, __VA_ARGS__); \
        }
#else
#    define SOMEIP_DBG(mask, ...)
#endif /* SOPEIP_SD_DBG_ON */

/* typedefs */

/* forward declarations */

LOCAL STATUS servDiscReleaseTimers(SERVICE_DISCOVERY* pSd);

#if 0
LOCAL STATUS servDiscRecvTimerInit (SERVICE_DISCOVERY * pSd);
LOCAL STATUS servDiscRecvTimerStart (SERVICE_DISCOVERY * pSd);
LOCAL void   servDiscRecvTimerHnd (SERVICE_DISCOVERY * pSd);
#endif
LOCAL STATUS servDiscRecvTimerDelete(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscRecvTimerStop(SERVICE_DISCOVERY* pSd);

LOCAL STATUS servDiscMainPhaseTimerInit(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscMainPhaseTimerStart(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscMainPhaseTimerStop(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscMainPhaseTimerDelete(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscMainPhaseTimerHnd(SOMEIP_TIMER* t, void* arg);

LOCAL STATUS servDiscOfferDebTimerInit(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscOfferDebTimerStart(SERVICE_DISCOVERY* pSd, BOOL first);
LOCAL STATUS servDiscOfferDebTimerStop(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscOfferDebTimerDelete(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscOfferDebTimerHnd(SOMEIP_TIMER* t, void* arg);

LOCAL STATUS servDiscFindDebTimerInit(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscFindDebTimerStart(SERVICE_DISCOVERY* pSd, BOOL first);
LOCAL STATUS servDiscFindDebTimerStop(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscFindDebTimerDelete(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscFindDebTimerHnd(SOMEIP_TIMER* t, void* arg);

LOCAL STATUS servDiscTtlTimerInit(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscTtlTimerStart(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscTtlTimerStop(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscTtlTimerDelete(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscTtlTimerHnd(SOMEIP_TIMER* t, void* arg);

LOCAL STATUS servDiscRepTimerInit(REP_TIMER_NODE* pRepTmrNode, SOMEIP_TIMER_CONNECT_FUNC pFunc);
LOCAL STATUS servDiscRepTimerStart(REP_TIMER_NODE* repTmrNode);
LOCAL STATUS servDiscRepTimerStop(REP_TIMER_NODE* pRepTmrNode);
#if 0
LOCAL STATUS servDiscRepTimerDelete (REP_TIMER_NODE * pRepTmrNode);
#endif
LOCAL void servDiscOffRepTimerHnd(SOMEIP_TIMER* t, void* arg);
LOCAL void servDiscFindRepTimerHnd(SOMEIP_TIMER* t, void* arg);

LOCAL SD_SERVICE_NODE* servDiscServNodeNew(serviceNode* pSn);
LOCAL SD_SERVICE_NODE* servDiscColServFind(SERV_LST* colServLst, SD_SERVICE serv, SD_INSTANCE inst);
LOCAL SD_SERVICE_NODE* servDiscColServAdd(SERV_LST* colServLst, serviceNode* pSn);
LOCAL void servDiscColEntServRem(SERV_LST* colSrvLst, SD_SERVICE_NODE* pSrvNode);
LOCAL void servDiscColEntServHeadRem(SERV_LST* colSrvLst, SD_SERVICE_NODE* pSrvNode);
LOCAL void servDiscMoveServList(SERV_LST* pColServLst, SERV_LST* pServLst);
LOCAL REP_TIMER_NODE* servDiscRepTimerAdd(SERVICE_DISCOVERY* pSd,
    REP_TMR_LST* pRepTmrLst,
    SERV_LST* pEntLst,
    uint32_t rep,
    uint32_t del);
LOCAL void servDiscRepTimerDel(REP_TMR_LST* pRepTmrLst, REP_TIMER_NODE* pRepTmrNode);
LOCAL BOOL servDiscRepTimerExists(const REP_TMR_LST* pRepTmrLst, const REP_TIMER_NODE* const pRepTmrNode);
LOCAL STATUS servDiscRepOffMoveToMainPhase(SERVICE_DISCOVERY* pSd, REP_TIMER_NODE* pRepTmrNode);
LOCAL void servDiscRebootFlagSet(SOMEIP_SD_MESSAGE* pSdMsg, BOOL rebFlag);
LOCAL SES_NODE* servDiscSessionNodeFind(SES_LST* pLst, ADDR_INFO* pAddr);
LOCAL SES_NODE* servDiscSessionTxGet(SERVICE_DISCOVERY* pSd, ADDR_INFO* toAddr);
LOCAL void servDiscSessionTxInc(SERVICE_DISCOVERY* pSd, ADDR_INFO* toAddr);
LOCAL BOOL servDiscRebootDetect(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pSdMsg, ADDR_INFO* pToAddr);
LOCAL BOOL servDiscIsRecentLastOffer(SERVICE_DISCOVERY* pSd);
LOCAL SOMEIP_SD_MESSAGE* servDiscSdMessageNew(void);
LOCAL void servDiscSdMessageDelete(SOMEIP_SD_MESSAGE* pSd);
LOCAL SOMEIP_SD_MESSAGE* servDiscMsgCreate(SERVICE_DISCOVERY* pThis, BOOL toSend);
LOCAL BOOL servDiscHeaderValidation(SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL BOOL servDiscOptionIpv4EpDeserial(SOMEIP_SD_MESSAGE* pSdMsg, SOMEIP_OPTION_LEN length, BOOL isMulti);
LOCAL BOOL servDiscOptionDeserial(SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL BOOL servDiscEntryServDeserial(SOMEIP_SD_MESSAGE* pSdMsg, ENTRY* pEntry);
LOCAL BOOL servDiscEntryEvGrDeserial(SOMEIP_SD_MESSAGE* pSdMsg, ENTRY* pEntry);
LOCAL BOOL servDiscEntryDeserial(SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL BOOL servDiscMsgDeserialize(SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL void servDiscProcServEntryFind(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL void servDiscProcServEntryOffer(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL STATUS servDiscServiceCleanOffer(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscProcEvgrEntrySub(SERVICE_DISCOVERY* pSd,
    ENTRY* pEntry,
    SOMEIP_SD_MESSAGE* pRxMsg,
    SOMEIP_SD_MESSAGE* pTxMsg);
LOCAL void servDiscProcEvgrEntrySubAck(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pMsg);
LOCAL void servDiscMsgOptListClean(OPT_LST* pOptLst);
LOCAL OPT_LST* servDiscMsgGetOpt(SOMEIP_SD_MESSAGE* pSdMsg, ENTRY* pEntry, OPT_LST* pOptLst);
LOCAL void servDiscProcServEntry(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL void servDiscProcEvgrEntry(SERVICE_DISCOVERY* pSd,
    ENTRY* pEntry,
    SOMEIP_SD_MESSAGE* pRxMsg,
    SOMEIP_SD_MESSAGE* pTxMsg);
LOCAL void servDiscMsgEntryListCleanup(SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL void servDiscMsgOptionListCleanup(SOMEIP_SD_MESSAGE* pSdMsg);
LOCAL void servDiscListsCleanup(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscSesListCleanup(SERVICE_DISCOVERY* pSd);
LOCAL void servDiscReleaseRepTmrs(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscGetRemEpAddr(OPT_LST* pOptLst, ADDR_INFO* pAddr);
LOCAL ENTRY_NODE* servDiscMsgInsServEn(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, SD_SERVICE_NODE* pSdSn);
LOCAL ENTRY_NODE* servDiscMsgInsEvgrEn(SOMEIP_SD_MESSAGE* pMsg, EVGR_ENTRY* pEe);
LOCAL ENTRY_NODE* servDiscMsgInsEntry(SOMEIP_SD_MESSAGE* pMsg, ENTRY* pEn);
LOCAL ENTRY* servDiscEntryCopy(ENTRY* pEn);
LOCAL STATUS servDiscMsgInsOpt(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, OPT_LST* pOptLst, ENTRY_NODE* pEnN);
LOCAL STATUS servDiscMsgInsServOpt(SERVICE_DISCOVERY* pSd,
    SOMEIP_SD_MESSAGE* pMsg,
    SD_SERVICE_NODE* pSdSn,
    ENTRY_NODE* pEnN);
LOCAL STATUS servDiscMsgAddServ(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, SERV_LST* pServLst);
LOCAL STATUS servDiscSendServLst(SERVICE_DISCOVERY* pSd, SERV_LST* pServLst, BOOL isMcast);
LOCAL BOOL servDiscEntrySerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg);
LOCAL BOOL servDiscOptionIpSerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, OPTION_NODE* pOpN);
LOCAL BOOL servDiscOptionCfgSerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, OPTION_NODE* pOpN);
LOCAL BOOL servDiscOptionSerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg);
LOCAL BOOL servDiscMsgSerialize(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg);
LOCAL STATUS servDiscSerSend(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, BOOL isMcast, ADDR_INFO* pTgtAddr);
LOCAL SOMEIP_SD_MESSAGE* servDiscMsgRespCreate(SERVICE_DISCOVERY* pSd);
LOCAL STATUS servDiscSendEvg(SERVICE_DISCOVERY* pSd, EVGR_ENTRY* pEe, OPT_LST* pOptLst, serviceNode* pSnOff);
LOCAL BOOL servDiscMsgIsAnySub(SERVICE_DISCOVERY* pSd, ENTRY* pEn, SOMEIP_SD_MESSAGE* pRxMsg);

/*******************************************************************************
 *
 * servDiscNew - allocate new service discovery
 *
 * This routine allocates and initializes a new service discovery isntance:
 *
 * RETURNS: pointer to the new service discovery
 */

SERVICE_DISCOVERY* servDiscNew(void* pItsApp)
{
    SERVICE_DISCOVERY* pSd;

    pSd = (SERVICE_DISCOVERY*)calloc(1, sizeof(SERVICE_DISCOVERY));
    if (pSd == NULL) {
        return NULL;
    }

    pSd->pItsApp = pItsApp;

    return pSd;
}

/*******************************************************************************
 *
 * servDiscDelete - delete service discovery
 *
 * This routine cleans up the service discovery and frees the allocated memory.
 *
 * RETURNS: N/A
 */

void servDiscDelete(SERVICE_DISCOVERY* pSd)
{
    if (pSd != NULL) {
        (void)servDiscServiceCleanOffer(pSd);
        servDiscReleaseRepTmrs(pSd);
        servDiscReleaseTimers(pSd);
        servDiscSesListCleanup(pSd);
        servDiscListsCleanup(pSd);
        (void)pthread_mutex_destroy(&pSd->colOffLstMutex);
        (void)pthread_mutex_destroy(&pSd->colReqLstMutex);
        (void)pthread_mutex_destroy(&pSd->mPhOffSerListMutex);
        (void)pthread_mutex_destroy(&pSd->findRepTmrLstMutex);
        (void)pthread_mutex_destroy(&pSd->offRepTmrLstMutex);
        free(pSd);
    }
}

/*******************************************************************************
 *
 * servDiscSesListCleanup - clear sessions list
 *
 * This routine cleans up sent sessions list and received sessions list.
 *
 * RETURNS: N/A
 */
LOCAL void servDiscSesListCleanup(SERVICE_DISCOVERY* pSd)
{
    SES_NODE* pSesNode;

    /* clear sent sessions list */
    while (!SLIST_EMPTY(&(pSd->sesTxLst))) {
        pSesNode = SLIST_FIRST(&(pSd->sesTxLst));
        SLIST_REMOVE_HEAD(&(pSd->sesTxLst), node);
        free(pSesNode);
    }

    /* clear received sessions list */

    while (!SLIST_EMPTY(&(pSd->sesRxLst))) {
        pSesNode = SLIST_FIRST(&(pSd->sesRxLst));
        SLIST_REMOVE_HEAD(&(pSd->sesRxLst), node);
        free(pSesNode);
    }
}

/*******************************************************************************
 *
 * servDiscListsCleanup - clear collected offers and requests
 *
 * This routine cleans up collected offers list and collected requests list.
 *
 * RETURNS: N/A
 */
LOCAL void servDiscListsCleanup(SERVICE_DISCOVERY* pSd)
{
    SD_SERVICE_NODE* pSrvNode;

    /* clear offers list
     *
     * clear list after servDiscOfferDebTimerHnd timer stopped
     */

    pthread_mutex_lock(&pSd->colOffLstMutex);
    while (!SLIST_EMPTY(&(pSd->colOffLst))) {
        pSrvNode = SLIST_FIRST(&(pSd->colOffLst));
        servDiscColEntServHeadRem(&pSd->colOffLst, pSrvNode);
    }
    pthread_mutex_unlock(&pSd->colOffLstMutex);

    /*
     * clear requests list
     *
     * clear lists afte servDiscFindDebTimerHnd timer stopped
     */

    pthread_mutex_lock(&pSd->colReqLstMutex);
    while (!SLIST_EMPTY(&(pSd->colReqLst))) {
        pSrvNode = SLIST_FIRST(&(pSd->colReqLst));
        servDiscColEntServHeadRem(&pSd->colReqLst, pSrvNode);
    }
    pthread_mutex_unlock(&pSd->colReqLstMutex);
}

/*******************************************************************************
 *
 * servDiscReleaseRepTmrs - clear offer and find rep phase timers
 *
 * This routine cleans up offer and find rep phase timers lists.
 *
 * RETURNS: N/A
 */
LOCAL void servDiscReleaseRepTmrs(SERVICE_DISCOVERY* pSd)
{
    REP_TIMER_NODE* pRepTmrNode;

    /* offer rep timers released in servDiscServiceCleanOffer */

    /* release find rep timeres */

    pthread_mutex_lock(&pSd->findRepTmrLstMutex);
    while (!SLIST_EMPTY(&(pSd->findRepTmrLst))) {
        pRepTmrNode = SLIST_FIRST(&(pSd->findRepTmrLst));
        pthread_mutex_lock(&pRepTmrNode->mutex);
        servDiscRepTimerStop(pRepTmrNode);
        SLIST_REMOVE_HEAD(&(pSd->findRepTmrLst), node);
        pthread_cond_signal(&pRepTmrNode->cond);
        pthread_mutex_unlock(&pRepTmrNode->mutex);
    }
    pthread_mutex_unlock(&pSd->findRepTmrLstMutex);
}

/*******************************************************************************
*
* servDiscInit - initialize service discovery
*
* This routine initializes service discovery instance.
* Generate random initial delay in [min..max] range.

* RETURNS: OK if initialization succeeds, ERROR otherwise (including NULL
* parameter).
*/

STATUS servDiscInit(SERVICE_DISCOVERY* pSd)
{
    uint32_t initDelMin;
    uint32_t initDelMax;
    struct timeval srnadTimeSeed;

    STATUS rc = OK;

    if (pSd == NULL) {
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - init ...");

    pSd->maxMsgSz = SOMEIP_SD_MAX_UDP_PAYLOAD;
    pSd->session = SOMEIP_SESSION_ID_INIT; /* PRS_SOMEIPSD_00158 */
    /* PRS_SOMEIPSD_00159 */

    initDelMin = pSd->pCfg->sdInitDelayMin;
    initDelMax = pSd->pCfg->sdInitDelayMax;

    gettimeofday(&srnadTimeSeed, NULL);
    srand((unsigned int)(srnadTimeSeed.tv_usec * srnadTimeSeed.tv_sec));

    pSd->initDel = rand() % (initDelMax - initDelMin) + initDelMin;
    pSd->repMax = pSd->pCfg->sdRepMax;
    pSd->findDebTime = SOMEIP_SD_DEFAULT_FIND_DEBOUNCE_TIME;
    pSd->offerDebTime = SOMEIP_SD_DEFAULT_OFFER_DEBOUNCE_TIME;
    pSd->cycOffDel = pSd->pCfg->sdCycOffDelay;
    pSd->repBaseDel = pSd->pCfg->sdRepBaseDelay;
    pSd->ttlTime = pSd->cycOffDel / 2;
    pSd->rcvTimeout = pSd->pCfg->sdCycOffDelay + pSd->pCfg->sdCycOffDelay / 10;

    /* initialize sessions lists */

    SLIST_INIT(&pSd->sesTxLst);
    SLIST_INIT(&pSd->sesRxLst);

    /* initialize state machine lists */

    SLIST_INIT(&pSd->colOffLst);
    SLIST_INIT(&pSd->colReqLst);
    SLIST_INIT(&pSd->offRepTmrLst);
    SLIST_INIT(&pSd->findRepTmrLst);
    SLIST_INIT(&pSd->mPhOffLst);

    /* initialize timers */

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - init timers ...");
    rc |= servDiscMainPhaseTimerInit(pSd);
    rc |= servDiscOfferDebTimerInit(pSd);
    rc |= servDiscFindDebTimerInit(pSd);
    rc |= servDiscTtlTimerInit(pSd);

    if (rc != OK) {
        (void)servDiscReleaseTimers(pSd);
        return ERROR;
    }

    if (pthread_mutex_init(&pSd->colOffLstMutex, NULL) != 0) {
        (void)servDiscReleaseTimers(pSd);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - failed to initialize mutex for offered "
            "services list");
        return ERROR;
    }

    if (pthread_mutex_init(&pSd->colReqLstMutex, NULL) != 0) {
        (void)servDiscReleaseTimers(pSd);
        (void)pthread_mutex_destroy(&pSd->colOffLstMutex);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - failed to initialize mutex for requested "
            "services list");
        return ERROR;
    }

    if (pthread_mutex_init(&pSd->mPhOffSerListMutex, NULL) != 0) {
        (void)servDiscReleaseTimers(pSd);
        (void)pthread_mutex_destroy(&pSd->colReqLstMutex);
        (void)pthread_mutex_destroy(&pSd->colOffLstMutex);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - failed to initialize mutex for main phase "
            "offered services list");
        return ERROR;
    }

    if (pthread_mutex_init(&pSd->findRepTmrLstMutex, NULL) != 0) {
        (void)servDiscReleaseTimers(pSd);
        (void)pthread_mutex_destroy(&pSd->colReqLstMutex);
        (void)pthread_mutex_destroy(&pSd->colOffLstMutex);
        (void)pthread_mutex_destroy(&pSd->mPhOffSerListMutex);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - failed to initialize mutex for find rep "
            "phase timers list");
        return ERROR;
    }

    if (pthread_mutex_init(&pSd->offRepTmrLstMutex, NULL) != 0) {
        (void)servDiscReleaseTimers(pSd);
        (void)pthread_mutex_destroy(&pSd->colReqLstMutex);
        (void)pthread_mutex_destroy(&pSd->colOffLstMutex);
        (void)pthread_mutex_destroy(&pSd->mPhOffSerListMutex);
        (void)pthread_mutex_destroy(&pSd->findRepTmrLstMutex);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - failed to initialize mutex for offer rep "
            "phase timers list");
        return ERROR;
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscStart - start service discovery
 *
 * This routine starts service discovery mechanism.
 *
 * RETURNS: OK if all the steps are executed successfully, combined error codes.
 */

STATUS servDiscStart(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = OK;

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - starting ...");

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - starting main phase timer");

    rc = rc | servDiscMainPhaseTimerStart(pSd);

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - starting offer debounce timer");
    rc = rc | servDiscOfferDebTimerStart(pSd, TRUE);

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - starting find debounce timer");
    rc = rc | servDiscFindDebTimerStart(pSd, TRUE);

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - starting ttl timer");
    rc = rc | servDiscTtlTimerStart(pSd);

    /* if any timer failed to start, then stop also the others */

    if (rc != OK) {
        (void)servDiscMainPhaseTimerStop(pSd);
        (void)servDiscOfferDebTimerStop(pSd);
        (void)servDiscFindDebTimerStop(pSd);
        (void)servDiscTtlTimerStop(pSd);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscServiceRequest - SD request service
 *
 * This routine is used to request service from router manager to Service
 * Discovery.
 *
 * RETURNS: ERROR if service:instace FIND request can not be triggered to SD, OK
 * otherwise (including the case when the service is already requested).
 */

STATUS servDiscServiceRequest(SERVICE_DISCOVERY* pSd, SERVICE serv, INSTANCE inst, serviceNode* pSn)
{
    SOMEIP_DBG(SOMEIP_DBG_FIND, "SOME/IP-SD - find service [0x%04X:0x%04X]", serv, inst);

    pthread_mutex_lock(&pSd->colReqLstMutex);
    if (servDiscColServFind(&pSd->colReqLst, serv, inst) == NULL) {
        if (servDiscColServAdd(&pSd->colReqLst, pSn) == NULL) {
            pthread_mutex_unlock(&pSd->colReqLstMutex);
            return ERROR;
        }
    }
    pthread_mutex_unlock(&pSd->colReqLstMutex);

    return OK;
}

/*******************************************************************************
 *
 * servDiscServiceStopRequest - SD stop request service
 *
 * This routine is used to stop request service from router manager to Service
 * Discovery.
 *
 * RETURNS: OK if service:instance found and removed, ERROR otherwise.
 */

STATUS servDiscServiceStopRequest(SERVICE_DISCOVERY* pSd, SERVICE serv, INSTANCE inst)
{
    SOMEIP_DBG(SOMEIP_DBG_OFFER,
        "SOME/IP-SD - stop request service "
        "[0x%04X:0x%04X]",
        serv,
        inst);

    /* INITIAL PHASE: not sent yet, just remove it */

    pthread_mutex_lock(&pSd->colReqLstMutex);
    SD_SERVICE_NODE* pSrvNode = servDiscColServFind(&pSd->colReqLst, serv, inst);
    if (pSrvNode != NULL) {
        servDiscColEntServRem(&pSd->colReqLst, pSrvNode);
        pthread_mutex_unlock(&pSd->colReqLstMutex);
        return OK;
    }
    pthread_mutex_unlock(&pSd->colReqLstMutex);

    /* REPETITION PHASE: remove the offer from repetition timer */

    pthread_mutex_lock(&pSd->findRepTmrLstMutex);
    REP_TIMER_NODE* pRepTmrNode = NULL;
    SLIST_FOREACH(pRepTmrNode, &pSd->findRepTmrLst, node)
    {
        pthread_mutex_lock(&pRepTmrNode->mutex);

        SD_SERVICE_NODE* pSrvNode = servDiscColServFind(&pRepTmrNode->servEntLst, serv, inst);

        /* remove service if found */
        if (pSrvNode != NULL) {
            servDiscColEntServRem(&pRepTmrNode->servEntLst, pSrvNode);

            /* remove the repetition timer if needed */
            if (SLIST_EMPTY(&pRepTmrNode->servEntLst)) {
                servDiscRepTimerStop(pRepTmrNode);
                servDiscRepTimerDel(&pSd->findRepTmrLst, pRepTmrNode);
            }
            pthread_cond_signal(&pRepTmrNode->cond);
            pthread_mutex_unlock(&pRepTmrNode->mutex);
            pthread_mutex_unlock(&pSd->findRepTmrLstMutex);
            return OK;
        }
        pthread_mutex_unlock(&pRepTmrNode->mutex);
    }
    pthread_mutex_unlock(&pSd->findRepTmrLstMutex);

    return ERROR;
}

/*******************************************************************************
 *
 * servDiscServiceOffer - SD offer service
 *
 * This routine is used to offer service from router manager to Service
 * Discovery.
 *
 * RETURNS: ERROR if service:instace can not be offered to SD, OK otherwise
 * (including the case when the service is already offered).
 */

STATUS servDiscServiceOffer(SERVICE_DISCOVERY* pSd, SERVICE serv, INSTANCE inst, serviceNode* pSn)
{
    SOMEIP_DBG(SOMEIP_DBG_OFFER, "SOME/IP-SD - offer service [0x%04X:0x%04X]", serv, inst);

    /* Sync with list search from servDiscOfferDebTimerHnd */

    pthread_mutex_lock(&pSd->colOffLstMutex);
    if (servDiscColServFind(&pSd->colOffLst, serv, inst) == NULL) {
        if (servDiscColServAdd(&pSd->colOffLst, pSn) == NULL) {
            pthread_mutex_unlock(&pSd->colOffLstMutex);
            return ERROR;
        }
    }
    pthread_mutex_unlock(&pSd->colOffLstMutex);

    return OK;
}

/*******************************************************************************
 *
 * servDiscServiceStopOffer - Service Discovery stop offer service
 *
 * This routine is used to stop offering service from router manager to Service
 * Discovery
 *
 * RETURNS: OK if offer successfully remove, ERROR if stop offer not sent.
 */

STATUS servDiscServiceStopOffer(SERVICE_DISCOVERY* pSd, SERVICE serv, INSTANCE inst, serviceNode* pSn)
{

    SD_SERVICE_NODE* pSrvNode;
    BOOL bRepPhaseFound = FALSE;
    BOOL bMainPhaseFound = FALSE;
    STATUS rc = OK;

    SOMEIP_DBG(SOMEIP_DBG_OFFER,
        "SOME/IP-SD - stop offer service "
        "[0x%04X:0x%04X]",
        serv,
        inst);

    /* INITIAL PHASE: not sent yet, just remove it */

    pthread_mutex_lock(&pSd->colOffLstMutex);
    pSrvNode = servDiscColServFind(&pSd->colOffLst, serv, inst);
    if (pSrvNode != NULL) {
        servDiscColEntServRem(&pSd->colOffLst, pSrvNode);
        pthread_mutex_unlock(&pSd->colOffLstMutex);
        return OK;
    }
    pthread_mutex_unlock(&pSd->colOffLstMutex);

    /* REPETITION PHASE: remove the offer from repetition timer */

    REP_TIMER_NODE* pRepTmrNode = NULL;
    pthread_mutex_lock(&pSd->offRepTmrLstMutex);
    SLIST_FOREACH(pRepTmrNode, &pSd->offRepTmrLst, node)
    {
        pthread_mutex_lock(&pRepTmrNode->mutex);
        SLIST_FOREACH(pSrvNode, &pRepTmrNode->servEntLst, node)
        {
            /* service offer found: remove the entry*/

            if ((pSrvNode->pSn->s.service == serv) && (pSrvNode->pSn->s.instance == inst)) {
                bRepPhaseFound = TRUE;
                break;
            }
        }

        /* service found on the current timer from list: remove the entry */

        if (bRepPhaseFound) {
            servDiscColEntServRem(&pRepTmrNode->servEntLst, pSrvNode);

            /* remove the repetition timer if needed */

            if (SLIST_EMPTY(&pRepTmrNode->servEntLst)) {
                servDiscRepTimerStop(pRepTmrNode);
                servDiscRepTimerDel(&pSd->offRepTmrLst, pRepTmrNode);
            }
            pthread_cond_signal(&pRepTmrNode->cond);
            pthread_mutex_unlock(&pRepTmrNode->mutex);
            break;
        }
        pthread_mutex_unlock(&pRepTmrNode->mutex);
    }
    pthread_mutex_unlock(&pSd->offRepTmrLstMutex);

    /* MAIN PHASE: remove the offer from main phase offers list */

    /* Sync deletion and insertion (servDiscRepOffMoveToMainPhase) */

    pthread_mutex_lock(&pSd->mPhOffSerListMutex);
    SLIST_FOREACH(pSrvNode, &pSd->mPhOffLst, node)
    {
        /* service offer found: remove the entry*/

        if ((pSrvNode->pSn->s.service == serv) && (pSrvNode->pSn->s.instance == inst)) {
            bMainPhaseFound = TRUE;
            servDiscColEntServRem(&pSd->mPhOffLst, pSrvNode);
            break;
        }
    }
    pthread_mutex_unlock(&pSd->mPhOffSerListMutex);

    /* create temporary list with the stopped offer to be sent */

    if (bRepPhaseFound || bMainPhaseFound) {
        SOMEIP_DBG(SOMEIP_DBG_OFFER, "SOME/IP-SD - SEND STOP OFFER");
        pSrvNode = servDiscServNodeNew(pSn);
        if (pSrvNode != NULL) {
            SERV_LST sendOffLst;
            SLIST_INIT(&sendOffLst);
            SLIST_INSERT_HEAD(&sendOffLst, pSrvNode, node);
            rc = servDiscSendServLst(pSd, &sendOffLst, TRUE);
            servDiscColEntServHeadRem(&sendOffLst, pSrvNode);
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscServiceCleanOffer - Service Discovery clean offered services
 *
 * This routine is used to remove offered services from router manager to Service
 * Discovery
 *
 * RETURNS: OK if clean successfully, ERROR if cleand offers not sent.
 */

LOCAL STATUS servDiscServiceCleanOffer(SERVICE_DISCOVERY* pSd)
{
    SD_SERVICE_NODE* pSrvNode = NULL;
    REP_TIMER_NODE* pRepTmrNode = NULL;
    STATUS rc = OK;
    /* REPETITION PHASE: clean the offers from repetition timer */

    pthread_mutex_lock(&pSd->offRepTmrLstMutex);
    SLIST_FOREACH(pRepTmrNode, &pSd->offRepTmrLst, node)
    {
        pthread_mutex_lock(&pRepTmrNode->mutex);
        servDiscRepTimerStop(pRepTmrNode);
        SLIST_FOREACH(pSrvNode, &(pRepTmrNode->servEntLst), node)
        {
            pSrvNode->pSn->s.ttl = SOMEIP_SD_TTL_EXP;
        }

        rc = servDiscSendServLst(pSd, &(pRepTmrNode->servEntLst), TRUE);

        while (!SLIST_EMPTY(&(pRepTmrNode->servEntLst))) {
            pSrvNode = SLIST_FIRST(&(pRepTmrNode->servEntLst));
            servDiscColEntServHeadRem(&pRepTmrNode->servEntLst, pSrvNode);
        }

        servDiscRepTimerDel(&pSd->offRepTmrLst, pRepTmrNode);
        pthread_cond_signal(&pRepTmrNode->cond);
        pthread_mutex_unlock(&pRepTmrNode->mutex);
    }
    pthread_mutex_unlock(&pSd->offRepTmrLstMutex);

    /*
     * MAIN PHASE: clean the offers from main phase list
     *
     * Sync with servDiscOffRepTimerHnd (wait to move rep offers to main phase)
     * and servDiscMainPhaseTimerHnd (prevent sending stop offer list same time
     * with offer list)
     */

    pthread_mutex_lock(&(pSd->mPhOffSerListMutex));
    if (!SLIST_EMPTY(&(pSd->mPhOffLst))) {

        SLIST_FOREACH(pSrvNode, &(pSd->mPhOffLst), node)
        {
            pSrvNode->pSn->s.ttl = SOMEIP_SD_TTL_EXP;
        }

        rc = servDiscSendServLst(pSd, &(pSd->mPhOffLst), TRUE);

        while (!SLIST_EMPTY(&(pSd->mPhOffLst))) {
            pSrvNode = SLIST_FIRST(&(pSd->mPhOffLst));
            servDiscColEntServHeadRem(&pSd->mPhOffLst, pSrvNode);
        }
    }
    pthread_mutex_unlock(&(pSd->mPhOffSerListMutex));

    return rc;
}

/*******************************************************************************
 *
 * servDiscHeaderValidation - validate message header fields
 *
 * This routine is used to validate the fields in the header.
 *
 * RETURNS: TRUE if all checked fields are valid, FALSE otherwise
 */

LOCAL BOOL servDiscHeaderValidation(SOMEIP_SD_MESSAGE* pSdMsg)
{
    SOMEIP_HEADER* pHdr;

    pHdr = pSdMsg->pMsg->pHdr;
    if (pHdr->protVer != SOMEIP_PROTOCOL_VERSION) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Invalid protocol version");
        return FALSE;
    }
    if (pHdr->ifaceVer != SOMEIP_INTERFACE_VERSION) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Invalid interface version");
        return FALSE;
    }
    if (pHdr->msgType != E_NOTIFICATION) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Invalid message type");
        return FALSE;
    }
    if (pHdr->retCode != E_OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Invalid return code");
        return FALSE;
    }

    return TRUE;
}

/*******************************************************************************
 *
 * servDiscOnMessage - received SD message event
 *
 * This routine is called when a SOME/IP-SD message is received in Router Manager
 * on the Service Discovery endpoint.
 * Message is already validated by the RM.
 *
 * RETURNS: OK if message processing done successfully, ERROR otherwise.
 */

STATUS servDiscOnMessage(SERVICE_DISCOVERY* pSd, uint8_t* data, LENGTH len, ADDR_INFO* pToAddr, ADDR_INFO* pFromAddr)
{
    SOMEIP_SD_MESSAGE* pRxMsg;
    SOMEIP_SD_MESSAGE* pTxMsg;
    SOMEIP_SERIAL* pSer;
    BOOL bRc = TRUE;
    ENTRY_NODE* pEntryNode = NULL;
    STATUS rc;

    SOMEIP_DBG(SOMEIP_DBG_MSG_RX, "SOME/IP-SD - servDiscOnMessage");

    pSd->curFromAddr = pFromAddr;

    /* create message for deserialization */

    pRxMsg = servDiscMsgCreate(pSd, FALSE); /* PRS_SOMEIPSD_00252 */
    if (pRxMsg == NULL) {
        return ERROR;
    }

    pSer = pRxMsg->pMsg->pSer;
    pSer->pData = data;
    pSer->size = len;

    bRc = servDiscMsgDeserialize(pRxMsg);

    if (!bRc) {
        servDiscSdMessageDelete(pRxMsg);
        return ERROR;
    }

    /* validate header */

    if (!servDiscHeaderValidation(pRxMsg)) {
        servDiscSdMessageDelete(pRxMsg);
        return ERROR;
    }

    pTxMsg = servDiscMsgRespCreate(pSd); /* PRS_SOMEIPSD_00252 */
    if (pTxMsg == NULL) {
        servDiscSdMessageDelete(pRxMsg);
        return ERROR;
    }

    /* reboot detection of the incoming message */

    bRc = servDiscRebootDetect(pSd, pRxMsg, pToAddr);
    if (bRc) {
        char addrStr[SOMEIP_IP_ADR_STR_LEN];
        (void)someipGetIpStr(&pFromAddr->addr, addrStr, SOMEIP_IP_ADR_STR_LEN);
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Reboot detected from IP [%s]", addrStr);

        /* TODO: to implement feature: handle subscription and service expire */
    }

    /* process received message and provide response */

    SLIST_FOREACH(pEntryNode, &pRxMsg->entLst, node)
    {
        ENTRY* pEntry = NULL;
        pEntry = pEntryNode->pEntry;

        switch (pEntry->type) {
        case (FIND_SERVICE):
        case (OFFER_SERVICE):
            servDiscProcServEntry(pSd, pEntry, pRxMsg);
            break;
        case (SUBSCRIBE_EVENTGROUP):
        case (SUBSCRIBE_EVENTGROUP_ACK):
            servDiscProcEvgrEntry(pSd, pEntry, pRxMsg, pTxMsg);
            break;
        default:
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Received unknown entry [%d]", pEntry->type);
            break;
        }
    }

    /* there are entries to be responded back */

    rc = OK;
    if (pTxMsg->entCnt != 0) {
        SOMEIP_DBG(SOMEIP_DBG_MSG_TX, "SOME/IP-SD - Send response back [%d] entries", pTxMsg->entCnt);

        rc = servDiscSerSend(pSd, pTxMsg, FALSE, NULL);
    }

    servDiscSdMessageDelete(pTxMsg);
    servDiscSdMessageDelete(pRxMsg);

    return rc;
}

/*******************************************************************************
 *
 * servDiscReleaseTimers - release timers
 *
 * This routine is used to release all timers.
 *
 * RETURNS: status
 */

LOCAL STATUS servDiscReleaseTimers(SERVICE_DISCOVERY* pSd)
{

    STATUS rc = OK;

    rc |= servDiscRecvTimerStop(pSd);
    rc |= servDiscRecvTimerDelete(pSd);
    rc |= servDiscMainPhaseTimerStop(pSd);
    rc |= servDiscMainPhaseTimerDelete(pSd);
    rc |= servDiscOfferDebTimerStop(pSd);
    rc |= servDiscOfferDebTimerDelete(pSd);
    rc |= servDiscFindDebTimerStop(pSd);
    rc |= servDiscFindDebTimerDelete(pSd);
    rc |= servDiscTtlTimerStop(pSd);
    rc |= servDiscTtlTimerDelete(pSd);

    if (rc != OK) {
        rc = ERROR;
    }

    return rc;
}

#if 0
/*******************************************************************************
*
* servDiscRecvTimerInit - initialize receive timer
*
* This creates the timer and connects to handler routine.
*
* RETURNS: OK if timer initialized, ERROR if can not create or connect.
*/

LOCAL STATUS servDiscRecvTimerInit
    (
    SERVICE_DISCOVERY * pSd
    )
    {
    pSd->rcvTimer = timerCreate ();
    if (pSd->rcvTimer == NULL)
        {
        SOMEIP_LOG (SOMEIP_LOG_ERROR,
                  "SOME/IP-SD - Failed to create receive timer");
        return ERROR;
        }

    timerConnect (pSd->rcvTimer,
                  (SOMEIP_TIMER_CONNECT_FUNC) servDiscRecvTimerHnd,
                  (void *) pSd);

    return OK;
    }
/*******************************************************************************
*
* servDiscRecvTimerStart - start receive timer
*
* This routine starts receive timer.
*
* RETURNS: OK timer started, ERROR if time can not be set.
*/

LOCAL STATUS servDiscRecvTimerStart
    (
    SERVICE_DISCOVERY * pSd
    )
    {
    int               rc;

    rc = timerSetTime (pSd->rcvTimer, pSd->rcvTimeout);
    if (rc != OK)
        {
        SOMEIP_LOG (SOMEIP_LOG_ERROR,
                  "Failled to start receive timer");
        return ERROR;
        }

    return OK;
    }

/*******************************************************************************
*
* servDiscRecvTimerHnd - message receive timer event
*
* This routine is called when timer expires.
* Not implemented yet, will be covered later.
*
* RETURNS: N/A
*/

LOCAL void servDiscRecvTimerHnd
    (
    SERVICE_DISCOVERY * pSd
    )
    {
    SOMEIP_DBG (SOMEIP_DBG_TIMER, "SOME/IP-SD - servDiscRecvTimerOnEvent");

    return;
    }
#endif /* 0 */

/*******************************************************************************
 *
 * servDiscRecvTimerDelete - delete receive timer
 *
 * This routine deletes receive timer.
 *
 * RETURNS: status returned by timer_cancel()
 */

LOCAL STATUS servDiscRecvTimerDelete(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->rcvTimer != NULL) {
        rc = (STATUS)timerDelete(pSd->rcvTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscRecvTimerStop - stop receive timer
 *
 * This routine stops receive timer.
 *
 * RETURNS: status returned by timer_cancel()
 */

LOCAL STATUS servDiscRecvTimerStop(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->rcvTimer != NULL) {
        rc = (STATUS)timerCancel(pSd->rcvTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscMainPhaseTimerInit - initialize main phase timer
 *
 * This creates the timer and connects to handler routine.
 *
 * RETURNS: OK if timer initialized, ERROR if can not create or connect timer.
 */

LOCAL STATUS servDiscMainPhaseTimerInit(SERVICE_DISCOVERY* pSd)
{
    pSd->mainPhaseTimer = timerCreate();
    if (pSd->mainPhaseTimer == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failed to create Main Phase timer");
        return ERROR;
    }

    timerConnect(pSd->mainPhaseTimer, (SOMEIP_TIMER_CONNECT_FUNC)servDiscMainPhaseTimerHnd, (void*)pSd);

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - Main phase timer created [%X]");

    return OK;
}

/*******************************************************************************
 *
 * servDiscMainPhaseTimerStart - start main phase timer
 *
 * This routine starts Main Phase timer.
 *
 * RETURNS: OK if timer starte, ERROR if time can not be set.
 */

LOCAL STATUS servDiscMainPhaseTimerStart(SERVICE_DISCOVERY* pSd)
{
    int rc;
    uint32_t dur;

    dur = pSd->cycOffDel;

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Start main phase timer, expire "
        "in [%d] ms",
        dur);

    rc = timerSetTime(pSd->mainPhaseTimer, dur);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failled to start Main Phase timer");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - Main phase timer started [%X]", pSd->mainPhaseTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscMainPhaseTimerStop - stop main phase timer
 *
 * This routine stops main phase timer.
 *
 * RETURNS: status returned by timer_cancel()
 */

LOCAL STATUS servDiscMainPhaseTimerStop(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->mainPhaseTimer != NULL) {
        rc = (STATUS)timerCancel(pSd->mainPhaseTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscMainPhaseTimerDelete - delete main phase timer
 *
 * This routine deletes main phase timer.
 *
 * RETURNS: status returned by timer_delete()
 */

LOCAL STATUS servDiscMainPhaseTimerDelete(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->mainPhaseTimer != NULL) {
        rc = (STATUS)timerDelete(pSd->mainPhaseTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscMainPhaseTimerHnd - main phase timer event
 *
 * This routine is called when timer expires.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscMainPhaseTimerHnd(SOMEIP_TIMER* t, void* arg)
{
    SERVICE_DISCOVERY* pSd;

    (void)t;

    pSd = (SERVICE_DISCOVERY*)arg;

    (void)servDiscMainPhaseTimerStop(pSd);

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - servDiscMainPhaseTimerOnEvent "
        "timer [%x]",
        t);

    /*
     * send message
     *
     * Sync with servDiscOffRepTimerHnd and servDiscServiceCleanOffer to send
     * a coherent list.
     */

    pthread_mutex_lock(&pSd->mPhOffSerListMutex);
    if (servDiscSendServLst(pSd, &pSd->mPhOffLst, TRUE) != OK) {
        SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - error sending on main phase", t);
    }
    pthread_mutex_unlock(&pSd->mPhOffSerListMutex);

    (void)servDiscMainPhaseTimerStart(pSd);

    return;
}

/*******************************************************************************
 *
 * servDiscOfferDebTimerInit - initialize offer debounce timer
 *
 * This creates the timer and connects to handler routine.
 *
 * RETURNS: OK if timer initialized, ERROR if can not create or connect timer
 */

LOCAL STATUS servDiscOfferDebTimerInit(SERVICE_DISCOVERY* pSd)
{
    pSd->offerTimer = timerCreate();
    if (pSd->offerTimer == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failed to create Offer debounce timer");
        return ERROR;
    }

    timerConnect(pSd->offerTimer, (SOMEIP_TIMER_CONNECT_FUNC)servDiscOfferDebTimerHnd, (void*)pSd);

    SOMEIP_DBG(SOMEIP_DBG_INIT,
        "SOME/IP-SD - Offer debounce timer created "
        "[%X]",
        pSd->offerTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscOfferDebTimerStart - start offer debounce timer
 *
 * This routine starts offer timer.
 *
 * RETURNS: OK if timer started, ERROR if time can not be set.
 */

LOCAL STATUS servDiscOfferDebTimerStart(SERVICE_DISCOVERY* pSd, BOOL first)
{
    uint32_t dur;
    int rc;

    if (first) {
        dur = pSd->initDel;
    } else {
        dur = pSd->offerDebTime;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Start offer debounce timer "
        "first [%d], expire in [%d] ms",
        first,
        dur);

    rc = timerSetTime(pSd->offerTimer, dur);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failled to start Offer debounce timer");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Offer debounce timer started "
        "[%X]",
        pSd->offerTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscOfferDebTimerStop - stop offer debounce timer
 *
 * This routine stops offer debounce timer.
 *
 * RETURNS: status returned by the timer_cancel()
 */

LOCAL STATUS servDiscOfferDebTimerStop(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->offerTimer != NULL) {
        rc = (STATUS)timerCancel(pSd->offerTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscOfferDebTimerDelete - delete offer debounce timer
 *
 * This routine deletes offer debounce timer.
 *
 * RETURNS: status returned by the timer_delete()
 */

LOCAL STATUS servDiscOfferDebTimerDelete(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->offerTimer != NULL) {
        rc = (STATUS)timerDelete(pSd->offerTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscOfferDebTimerHnd - offer debounce timer event
 *
 * This routine is called when timer expires.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscOfferDebTimerHnd(SOMEIP_TIMER* t, void* arg)
{
    SERVICE_DISCOVERY* pSd;
    uint32_t del;
    uint32_t rep;
    SERV_LST offLst;

    (void)t;

    pSd = (SERVICE_DISCOVERY*)arg;

    (void)servDiscOfferDebTimerStop(pSd);

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - servDiscOfferDebTimerHnd [%X]");

    /*
     * Search for any pending OFFER to be started, no new OFFER, restart timer.
     * Sync with servDiscServiceOffer.
     */

    pthread_mutex_lock(&pSd->colOffLstMutex);
    if (SLIST_EMPTY(&pSd->colOffLst)) {
        pthread_mutex_unlock(&pSd->colOffLstMutex);
        (void)servDiscOfferDebTimerStart(pSd, FALSE);
        return;
    }

    /*
     * create new repetition phase offer list with the currently collected
     * offers
     */
    servDiscMoveServList(&pSd->colOffLst, &offLst);

    /* start sending new OFFERs: send message out for the init phase */

    SOMEIP_DBG(SOMEIP_DBG_INIT_PHASE, "SOME/IP-SD - servDiscOfferDebTimerHnd - send message");
    (void)servDiscSendServLst(pSd, &offLst, TRUE);

    if (pSd->repMax != 0) /* enter Repetition Phase */
    {
        del = pSd->repBaseDel;
        rep = 1;
    } else /* enter directly to Main Phase */
    {
        del = pSd->cycOffDel;
        rep = 0;
    }

    /*
     * schedule Repetition phase
     * - create new timer for repetition phase
     * - each new timer has its own offer list
     */

    pthread_mutex_lock(&pSd->offRepTmrLstMutex);
    REP_TIMER_NODE* repTmrNode = servDiscRepTimerAdd(pSd, &pSd->offRepTmrLst, &offLst, rep, del);
    const STATUS tmrInitStatus = servDiscRepTimerInit(repTmrNode, &servDiscOffRepTimerHnd);
    pthread_mutex_unlock(&pSd->offRepTmrLstMutex);
    pthread_mutex_unlock(&pSd->colOffLstMutex);

    if (tmrInitStatus == OK) {
        (void)servDiscRepTimerStart(repTmrNode);
        (void)servDiscOfferDebTimerStart(pSd, FALSE);

        /* thread created by rep timer can be joined only in this thread */

        pthread_mutex_lock(&repTmrNode->mutex);
        while (!SLIST_EMPTY(&repTmrNode->servEntLst)) {
            pthread_cond_wait(&repTmrNode->cond, &repTmrNode->mutex);
        }
        if (repTmrNode->tmr != NULL) {
            timerDelete(repTmrNode->tmr);
        }
        pthread_mutex_unlock(&repTmrNode->mutex);

        pthread_mutex_destroy(&repTmrNode->mutex);
        pthread_cond_destroy(&repTmrNode->cond);
        free(repTmrNode);

        return;
    }

    /* restart offer debounce timer for the future new offers */

    (void)servDiscOfferDebTimerStart(pSd, FALSE);

    return;
}

/*******************************************************************************
 *
 * servDiscFindDebTimerInit - initialize find debounce timer
 *
 * This creates the timer and connects to handler routine.
 *
 * RETURNS: OK if timer initialized, ERROR if can not create and connect timer.
 */

LOCAL STATUS servDiscFindDebTimerInit(SERVICE_DISCOVERY* pSd)
{
    pSd->findTimer = timerCreate();
    if (pSd->findTimer == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failed to create find debounce timer");
        return ERROR;
    }

    timerConnect(pSd->findTimer, (SOMEIP_TIMER_CONNECT_FUNC)servDiscFindDebTimerHnd, (void*)pSd);

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Find debounce timer created "
        "[%X]",
        pSd->findTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscFindDebTimerStart - start find debounce timer
 *
 * This routine starts find debounce timer.
 *
 * RETURNS: OK if timer started, ERROR if time can not be set.
 */

LOCAL STATUS servDiscFindDebTimerStart(SERVICE_DISCOVERY* pSd, BOOL first)
{
    uint32_t dur;
    int rc;

    if (first) {
        dur = pSd->initDel;
    } else {
        dur = pSd->findDebTime;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOMEIP_DBGME/IP-SD - Start find timer first [%d], "
        "expire in [%d] ms",
        first,
        dur);

    rc = timerSetTime(pSd->findTimer, dur);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failled to start find timer");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Find debounce timer started "
        "[%X]",
        pSd->findTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscFindDebTimerStop - stop find debounce timer
 *
 * This routine stops find debounce timer.
 *
 * RETURNS: status returned by timer_cancel()
 */

LOCAL STATUS servDiscFindDebTimerStop(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->findTimer != NULL) {
        rc = (STATUS)timerCancel(pSd->findTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscFindDebTimerDelete - delete find debounce timer
 *
 * This routine deletes find debounce timer.
 *
 * RETURNS: status returned by timer_delete()
 */

LOCAL STATUS servDiscFindDebTimerDelete(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->findTimer != NULL) {
        rc = (STATUS)timerDelete(pSd->findTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscFindDebTimerHnd - start find debounce timer
 *
 * This routine is called when timer expires.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscFindDebTimerHnd(SOMEIP_TIMER* t, void* arg)
{
    SERVICE_DISCOVERY* pSd;
    uint32_t del;
    uint32_t rep;
    SERV_LST reqLst;

    (void)t;

    pSd = (SERVICE_DISCOVERY*)arg;

    servDiscFindDebTimerStop(pSd);

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - servDiscFindDebTimerHnd [%X]", t);

    /*
     * search for any pending FIND to be started, no new FIND, restart timer
     * Sync with servDiscServiceRequest.
     * */

    pthread_mutex_lock(&pSd->colReqLstMutex);
    if (SLIST_EMPTY(&pSd->colReqLst)) {
        pthread_mutex_unlock(&pSd->colReqLstMutex);
        (void)servDiscFindDebTimerStart(pSd, FALSE);
        return;
    }

    /*
     * create new repetition phase request list with the currently collected
     * requests
     */

    servDiscMoveServList(&pSd->colReqLst, &reqLst);
    pthread_mutex_unlock(&pSd->colReqLstMutex);

    /* start sending new FINDs: send message out for the init phase */

    SOMEIP_DBG(SOMEIP_DBG_INIT_PHASE, "SOME/IP-SD - servDiscFindDebTimerHnd - send message");
    (void)servDiscSendServLst(pSd, &reqLst, TRUE);

    /* enter Repetition Phase */

    del = pSd->repBaseDel;
    rep = 1;

    /*
     * schedule Repetition phase
     * - create new timer for repetition phase
     * - each new timer has its own find entries list
     */

    pthread_mutex_lock(&pSd->findRepTmrLstMutex);
    REP_TIMER_NODE* repTmrNode = servDiscRepTimerAdd(pSd, &pSd->findRepTmrLst, &reqLst, rep, del);
    const STATUS tmrInitStatus = servDiscRepTimerInit(repTmrNode, servDiscFindRepTimerHnd);
    pthread_mutex_unlock(&pSd->findRepTmrLstMutex);

    if (tmrInitStatus == OK) {
        pthread_t thread = repTmrNode->tmr->thread;
        (void)servDiscRepTimerStart(repTmrNode);
        (void)servDiscFindDebTimerStart(pSd, FALSE);

        /* thread created by rep timer can be joined only in this thread */
        if (0 != pthread_join(thread, NULL)) {
            SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not join rep timer thread.");
        }
        return;
    }

    /* restart offer debounce timer for the future new offers */

    (void)servDiscFindDebTimerStart(pSd, FALSE);

    return;
}

/*******************************************************************************
 *
 * servDiscTtlTimerInit - initialize ttl timer
 *
 * This creates the timer and connects to handler routine.
 *
 * RETURNS: OK if timer initialized, ERROR if can not create or connect timer.
 */

LOCAL STATUS servDiscTtlTimerInit(SERVICE_DISCOVERY* pSd)
{
    pSd->ttlTimer = timerCreate();
    if (pSd->ttlTimer == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failed to create ttl timer");
        return ERROR;
    }

    timerConnect(pSd->ttlTimer, (SOMEIP_TIMER_CONNECT_FUNC)servDiscTtlTimerHnd, (void*)pSd);

    SOMEIP_DBG(SOMEIP_DBG_INIT, "SOME/IP-SD - TTL timer created [%X]", pSd->ttlTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscTtlTimerStart - start ttl timer
 *
 * This routine starts ttl timer.
 *
 * RETURNS: OK if timer started, ERROR if time can not be set.
 */

LOCAL STATUS servDiscTtlTimerStart(SERVICE_DISCOVERY* pSd)
{
    int rc;
    uint32_t dur;

    dur = pSd->ttlTime;
    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Start ttl timer, expire in [%d]"
        " ms",
        dur);

    rc = timerSetTime(pSd->ttlTimer, dur);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failled to start ttl timer");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - TTL timer started [%X]", pSd->ttlTimer);

    return OK;
}

/*******************************************************************************
 *
 * servDiscTtlTimerStop - stop offer timer
 *
 * This routine stops offer timer.
 *
 * RETURNS: status returned by timer_cancel()
 */

LOCAL STATUS servDiscTtlTimerStop(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->ttlTimer != NULL) {
        rc = (STATUS)timerCancel(pSd->ttlTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscTtlTimerDelete - delete offer timer
 *
 * This routine deletes offer timer.
 *
 * RETURNS: status returned by timer_delete()
 */

LOCAL STATUS servDiscTtlTimerDelete(SERVICE_DISCOVERY* pSd)
{
    STATUS rc = ERROR;

    if (pSd->ttlTimer != NULL) {
        rc = (STATUS)timerDelete(pSd->ttlTimer);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscTtlTimerHnd - ttl timer handler
 *
 * This routine is called when timer expires.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscTtlTimerHnd(SOMEIP_TIMER* t, void* arg)
{
    SERVICE_DISCOVERY* pSd;

    (void)t;

    pSd = (SERVICE_DISCOVERY*)arg;
    (void)pSd;

    /* currently pSd is not used, but it will be needed for future updates */

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - servDiscTtlTimerHnd [%X]", t);

    return;
}

/*******************************************************************************
 *
 * servDiscRepTimerInit - initialize repetition phase timer
 *
 * This creates the timer and connects to handler routine.
 *
 * RETURNS: OK if timer initialized, ERROR if can not create or connect timer.
 */

LOCAL STATUS servDiscRepTimerInit(REP_TIMER_NODE* pRepTmrNode, SOMEIP_TIMER_CONNECT_FUNC pFunc)
{
    if (pthread_mutex_init(&pRepTmrNode->mutex, NULL) != 0) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - Failed to initialize mutex for repetion "
            "timer node");
        return ERROR;
    }

    if (pthread_cond_init(&pRepTmrNode->cond, NULL) != 0) {
        pthread_mutex_destroy(&pRepTmrNode->mutex);
        SOMEIP_LOG(SOMEIP_LOG_ERROR,
            "SOME/IP-SD - Failed to initialize condition for repetion "
            "timer node");
        return ERROR;
    }

    pRepTmrNode->tmr = timerCreate();
    if (pRepTmrNode->tmr == NULL) {
        pthread_mutex_destroy(&pRepTmrNode->mutex);
        pthread_cond_destroy(&pRepTmrNode->cond);
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failed to create repetition timer");
        return ERROR;
    }

    timerConnect(pRepTmrNode->tmr, pFunc, (void*)pRepTmrNode);

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - Repetition timer created [%X]", pRepTmrNode->tmr);

    return OK;
}

/*******************************************************************************
 *
 * servDiscRepTimerStart - start repetition timer
 *
 * This routine starts repetition timer.
 *
 * RETURNS: OK if timer started, ERROR if time can not be set.
 */

LOCAL STATUS servDiscRepTimerStart(REP_TIMER_NODE* repTmrNode)
{
    uint32_t dur = repTmrNode->del;

    SOMEIP_DBG(SOMEIP_DBG_TIMER,
        "SOME/IP-SD - Start repetition timer, expire "
        "in [%d] ms",
        dur);

    if (timerSetTime(repTmrNode->tmr, dur) != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-SD - Failled to start repetition timer");
        return ERROR;
    }

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - Repetition timer started [%X]", repTmrNode->tmr);

    return OK;
}

/*******************************************************************************
 *
 * servDiscRepTimerStop - stop repetition timer
 *
 * This routine stops repetition timer.
 *
 * RETURNS: status returned by timerCancel()
 */

LOCAL STATUS servDiscRepTimerStop(REP_TIMER_NODE* pRepTmrNode)
{
    if (pRepTmrNode->tmr == NULL) {
        /* this may occur when handler execution exceeds the timer period/timeout value */
        SOMEIP_DBG(SOMEIP_DBG_ERROR, "SOME/IP-SD - Repetition timer is null");
        return ERROR;
    }
    return timerCancel(pRepTmrNode->tmr);
}

#if 0
/*******************************************************************************
*
* servDiscRepTimerDelete - delete repetition timer
*
* This routine deletes repetition timer.
*
* RETURNS: status returned by timer_delete()
*/

LOCAL STATUS servDiscRepTimerDelete
  (
  REP_TIMER_NODE * pRepTmrNode
  )
  {
  return timerDelete (pRepTmrNode->tmr);
  }
#endif

/*******************************************************************************
 *
 * servDiscOffRepTimerHnd - offer repetition timer handler
 *
 * This routine is called when timer expires.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscOffRepTimerHnd(SOMEIP_TIMER* t, void* arg)
{
    SERVICE_DISCOVERY* pSd;
    REP_TIMER_NODE* pRepTmrNode;
    BOOL repPhExit = FALSE;

    (void)t;

    pRepTmrNode = (REP_TIMER_NODE*)arg;
    pSd = (SERVICE_DISCOVERY*)pRepTmrNode->pSd;

    (void)servDiscRepTimerStop(pRepTmrNode);

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - servDiscOffRepTimerHnd [%X]", t);

    /* no repetition phase required, move to main phase */

    if (pRepTmrNode->rep == 0) {
        /*
         * Sync main phase list before multicasting it from
         * servDiscMainPhaseTimerHnd and servDiscServiceCleanOffer to other
         * nodes.
         */

        pthread_mutex_lock(&pSd->mPhOffSerListMutex);
        (void)servDiscRepOffMoveToMainPhase(pSd, pRepTmrNode);
        pthread_mutex_unlock(&pSd->mPhOffSerListMutex);
    } else {
        /* still need to stay in repetition phase */

        if (pRepTmrNode->rep <= pSd->repMax) {
            /* double delay between repetitions */

            pRepTmrNode->del = pRepTmrNode->del * 2;
            pRepTmrNode->rep = pRepTmrNode->rep + 1;
        } else /* repetition phase passed */
        {
            if (servDiscIsRecentLastOffer(pSd)) /* last offer recent enough */
            {
                repPhExit = TRUE;
            } else {
                pRepTmrNode->del = pSd->cycOffDel;
                pRepTmrNode->rep = 0;
            }
        }

        /* send message */

        SOMEIP_DBG(SOMEIP_DBG_REPEAT_PHASE, "SOME/IP-SD - servDiscOffRepTimerHnd - send message");
        pthread_mutex_lock(&pRepTmrNode->mutex);
        (void)servDiscSendServLst(pSd, &pRepTmrNode->servEntLst, TRUE);
        pthread_mutex_unlock(&pRepTmrNode->mutex);

        /* move to the main phase or restart repetition phase */

        if (repPhExit) {
            /*
             * move the offers from current list to the main phase
             *
             * Sync main phase list before multicasting it from
             * servDiscMainPhaseTimerHnd and servDiscServiceCleanOffer
             * to other nodes.
             */

            pthread_mutex_lock(&pSd->mPhOffSerListMutex);
            (void)servDiscRepOffMoveToMainPhase(pSd, pRepTmrNode);
            pthread_mutex_unlock(&pSd->mPhOffSerListMutex);
        } else {
            (void)servDiscRepTimerStart(pRepTmrNode);
        }
    }

    return;
}

/*******************************************************************************
 *
 * servDiscFindRepTimerHnd - find repetition timer handler
 *
 * This routine is called when timer expires.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscFindRepTimerHnd(SOMEIP_TIMER* t, void* arg)
{
    SERVICE_DISCOVERY* pSd;
    REP_TIMER_NODE* pRepTmrNode;
    SD_SERVICE_NODE* pSerNode = NULL;
    BOOL repPhExit = FALSE;

    (void)t;

    pRepTmrNode = (REP_TIMER_NODE*)arg;
    pSd = (SERVICE_DISCOVERY*)pRepTmrNode->pSd;

    pthread_mutex_lock(&pRepTmrNode->mutex);
    (void)servDiscRepTimerStop(pRepTmrNode);

    SOMEIP_DBG(SOMEIP_DBG_TIMER, "SOME/IP-SD - servDiscFindRepTimerHnd [%X]", t);

    (void)servDiscSendServLst(pSd, &pRepTmrNode->servEntLst, TRUE);

    if (pRepTmrNode->rep <= pSd->repMax) /* still repetition phase */
    {
        /* double delay between repetitions */

        pRepTmrNode->del = pRepTmrNode->del * 2;
        pRepTmrNode->rep = pRepTmrNode->rep + 1;
    } else /* repetition phase passed */
    {
        repPhExit = TRUE;
    }

    /* send message */

    SOMEIP_DBG(SOMEIP_DBG_REPEAT_PHASE, "SOME/IP-SD - servDiscFindRepTimerHnd - send message");

    if (repPhExit) {
        /* move all FINDs to main phase but stop sending messages */
        SLIST_FOREACH(pSerNode, &pRepTmrNode->servEntLst, node)
        {
            pSerNode->pSn->isMainPhase = TRUE;
        }
        SLIST_INIT(&pRepTmrNode->servEntLst);
        pthread_mutex_lock(&pSd->findRepTmrLstMutex);
        servDiscRepTimerDel(&pSd->findRepTmrLst, pRepTmrNode);
        pthread_mutex_unlock(&pSd->findRepTmrLstMutex);
        pthread_cond_signal(&pRepTmrNode->cond);
        pthread_mutex_unlock(&pRepTmrNode->mutex);
        return;
    }

    pthread_mutex_unlock(&pRepTmrNode->mutex);
    (void)servDiscRepTimerStart(pRepTmrNode);

    return;
}

/*******************************************************************************
 *
 * servDiscColOfferServFind - find service:instance in the service list
 *
 * This routine is used to find a service:instance touple in the specified
 * service list.
 *
 * RETURNS: node if found, NULL otherwise
 */

LOCAL SD_SERVICE_NODE* servDiscColServFind(SERV_LST* servLst, SD_SERVICE serv, SD_INSTANCE inst)
{
    SD_SERVICE_NODE* pSerNode = NULL;

    SLIST_FOREACH(pSerNode, servLst, node)
    {
        if ((pSerNode->pSn->s.service == serv) && (pSerNode->pSn->s.instance == inst)) {
            return pSerNode;
        }
    }

    return NULL;
}

/*******************************************************************************
 *
 * servDiscServNodeNew - create a new service node
 *
 * This routine is used to create a new service node with the supplied info.
 *
 * RETURNS: node if successfully allocated, NULL otherwise
 */

LOCAL SD_SERVICE_NODE* servDiscServNodeNew(serviceNode* pSn)
{
    SD_SERVICE_NODE* pSdSrvNode;

    pSdSrvNode = malloc(sizeof(SD_SERVICE_NODE));
    if (pSdSrvNode == NULL) {
        return NULL;
    }
    SLIST_NEXT(pSdSrvNode, node) = NULL;
    pSdSrvNode->pSn = pSn;

    return pSdSrvNode;
}

/*******************************************************************************
 *
 * servDiscColServAdd - add service:instace in the collected service list
 *
 * This routine is used to add a service:instance in the specified service list
 * from router manager
 *
 * RETURNS: node if successfully allocated, NULL otherwise
 */

LOCAL SD_SERVICE_NODE* servDiscColServAdd(SERV_LST* colServLst, serviceNode* pSn)
{
    SD_SERVICE_NODE* pSrvNode;

    pSrvNode = servDiscServNodeNew(pSn);
    if (pSrvNode == NULL) {
        return NULL;
    }

    SLIST_INSERT_HEAD(colServLst, pSrvNode, node);

    return pSrvNode;
}

/*******************************************************************************
 *
 * servDiscColEntServRem - remove service:instance from the collected entries
 *
 * This routine is used to remove a service:instance from the list of specified
 * entries collected from router manager
 *
 * RETURNS: N/A
 */

LOCAL void servDiscColEntServRem(SERV_LST* srvLst, SD_SERVICE_NODE* pSrvNode)
{
    SLIST_REMOVE(srvLst, pSrvNode, sdServiceNode, node);
    free(pSrvNode);

    return;
}

/*******************************************************************************
 *
 * servDiscColEntServHeadRem - remove head from the list and free memory
 *
 * RETURNS: N/A
 */

LOCAL void servDiscColEntServHeadRem(SERV_LST* srvLst, SD_SERVICE_NODE* pSrvNode)
{
    SLIST_REMOVE_HEAD(srvLst, node);
    free(pSrvNode);

    return;
}

/*******************************************************************************
 *
 * servDiscMoveServList - move service list from source to dest
 *
 * RETURNS: N/A
 */

LOCAL void servDiscMoveServList(SERV_LST* src, SERV_LST* dest)
{
    SLIST_FIRST(dest) = SLIST_FIRST(src);

    SLIST_INIT(src);

    return;
}

/*******************************************************************************
 *
 * servDiscRepTimerAdd - add new node in the repetition timers list
 *
 * This routine is used to add a new timer entry in the repetition timers list.
 *
 * RETURNS: successfully allocated node, otherwise aborts
 */

LOCAL REP_TIMER_NODE* servDiscRepTimerAdd(SERVICE_DISCOVERY* pSd,
    REP_TMR_LST* pRepTmrLst,
    SERV_LST* pEntLst,
    uint32_t rep,
    uint32_t del)
{
    REP_TIMER_NODE* pRepTmrNode = calloc(1, sizeof(REP_TIMER_NODE));
    assert(pRepTmrNode);

    /* reuse the list references */
    SLIST_FIRST(&pRepTmrNode->servEntLst) = SLIST_FIRST(pEntLst);

    pRepTmrNode->pSd = pSd;
    pRepTmrNode->rep = rep;
    pRepTmrNode->del = del;

    SLIST_INSERT_HEAD(pRepTmrLst, pRepTmrNode, node);

    return pRepTmrNode;
}

/*******************************************************************************
 *
 * servDiscRepTimerExists - check if repetition timer node exists in the list
 *
 * RETURNS: TRUE if node is present in the list, FALSE otherwise
 */
LOCAL BOOL servDiscRepTimerExists(const REP_TMR_LST* pRepTmrLst, const REP_TIMER_NODE* const pRepTmrNode)
{
    REP_TIMER_NODE* pTmrNode = NULL;
    SLIST_FOREACH(pTmrNode, pRepTmrLst, node)
    {
        if (pRepTmrNode == pTmrNode) {
            return TRUE;
        }
    }
    return FALSE;
}

/*******************************************************************************
 *
 * servDiscRepTimerDel - delete repetition timer node
 *
 * This routine is used to delete a repetition timer node from the repetition
 * timers list.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscRepTimerDel(REP_TMR_LST* pRepTmrLst, REP_TIMER_NODE* pRepTmrNode)
{
    if (servDiscRepTimerExists(pRepTmrLst, pRepTmrNode)) {
        SLIST_REMOVE(pRepTmrLst, pRepTmrNode, repTimerNode, node);
        return;
    }
    SOMEIP_LOG(SOMEIP_LOG_WARN, "SOME/IP-SD - Timer node %p cannot be deleted", pRepTmrNode);
}

/*******************************************************************************
 *
 * servDiscRepOffMoveToMainPhase - move repetition offers to main phase
 *
 * This routine is used to move the offer entries from current repetition phase
 * into the main phase. Current repetition timer has its own offer list. Each
 * Offer entry shall be moved to the main phase offer list.
 *
 * RETURNS: OK
 */

LOCAL STATUS servDiscRepOffMoveToMainPhase(SERVICE_DISCOVERY* pSd, REP_TIMER_NODE* pRepTmrNode)
{
    SD_SERVICE_NODE* pSerNode;

    /* put the new list on the top of main phase list */

    pthread_mutex_lock(&pRepTmrNode->mutex);
    pSerNode = SLIST_FIRST(&pRepTmrNode->servEntLst);
    while (pSerNode != NULL) {
        if (SLIST_NEXT(pSerNode, node) == NULL) {
            break;
        }
        pSerNode = SLIST_NEXT(pSerNode, node);
    }
    SLIST_NEXT(pSerNode, node) = SLIST_FIRST(&pSd->mPhOffLst);
    SLIST_FIRST(&pSd->mPhOffLst) = SLIST_FIRST(&pRepTmrNode->servEntLst);

    /* timer stopped, only delete it */

    SLIST_INIT(&pRepTmrNode->servEntLst);
    pthread_mutex_lock(&pSd->offRepTmrLstMutex);
    servDiscRepTimerDel(&pSd->offRepTmrLst, pRepTmrNode);
    pthread_mutex_unlock(&pSd->offRepTmrLstMutex);
    pthread_cond_signal(&pRepTmrNode->cond);
    pthread_mutex_unlock(&pRepTmrNode->mutex);

    return OK;
}

/*******************************************************************************
 *
 * servDiscSdMessageNew - create new SOME/IP-SD message
 *
 * This routine allocates new SOME/IP-SD message.
 *
 * RETURNS:
 * - pointer to the new create message
 * - NULL - memory allocation fails
 *
 * SEE ALSO: someipSdMessageDelete()
 */

LOCAL SOMEIP_SD_MESSAGE* servDiscSdMessageNew(void)
{
    return (SOMEIP_SD_MESSAGE*)calloc(1, sizeof(SOMEIP_SD_MESSAGE));
}

/*******************************************************************************
 *
 * servDiscSdMessageDelete - delete SOME/IP-SD message
 *
 * This routine frees the existing SOME/IP-SD message.
 *
 * RETURNS: N/A
 *
 * SEE ALSO: someipSdMessageNew()
 */

LOCAL void servDiscSdMessageDelete(SOMEIP_SD_MESSAGE* pSdMsg)
{
    /* clean the data buffer only for tx messages (allocated by user) */
    if (pSdMsg->pMsg != NULL) {
        someipMessageDelete(pSdMsg->pMsg, pSdMsg->toSend ? NOT_RCV_MSG : RCV_MSG);
    }

    /* entries and options lists cleanup */

    servDiscMsgEntryListCleanup(pSdMsg);
    servDiscMsgOptionListCleanup(pSdMsg);
    free(pSdMsg);
}

/*******************************************************************************
 *
 * servDiscMsgCreate - create new service discovery message
 *
 * Create new service discovery message. If the message is created for sending
 * purposes then it is filled in with default fields values.
 *
 * RETURNS: pointer to the new SD message, or NULL if the message
 * can not be allocated.
 */

LOCAL SOMEIP_SD_MESSAGE* servDiscMsgCreate(SERVICE_DISCOVERY* pSd, BOOL toSend)
{
    SOMEIP_SD_MESSAGE* pSdMsg;
    SOMEIP_MESSAGE* pMsg;
    SOMEIP_HEADER* pHdr;

    pSdMsg = servDiscSdMessageNew();

    if (pSdMsg != NULL) {
        pMsg = someipMessageNew();
        if (pMsg == NULL) {
            servDiscSdMessageDelete(pSdMsg);
            return NULL;
        }
        pMsg->sz = pSd->maxMsgSz;
        if (toSend) /* for sent message data is set on reception */
        {
            pMsg->pData = malloc(pMsg->sz);
            if (pMsg->pData == NULL) {
                servDiscSdMessageDelete(pSdMsg);
                someipMessageDelete(pMsg, NOT_RCV_MSG);
                return NULL;
            }
        }

        if (someipMessageInit(pMsg) != OK) {
            someipMessageDelete(pMsg, NOT_RCV_MSG);
            servDiscSdMessageDelete(pSdMsg);
            return NULL;
        }
        pSdMsg->pMsg = pMsg;

        if (toSend) {
            pSdMsg->flags |= SOMEIP_SD_FLAG_UNICAST; /* PRS_SOMEIPSD_00540 */
            pHdr = pMsg->pHdr;
            pHdr->service = SOMEIP_SD_SERVICE;
            pHdr->method = SOMEIP_SD_METHOD;
            pHdr->length = SOMEIP_MSG_SD_INIT_LEN;
            pHdr->client = 0;
            pHdr->session = pSd->session;

            /* PRS_SOMEIPSD_00163 */

            pHdr->msgType = E_NOTIFICATION;

            /* PRS_SOMEIPSD_00164 */

            pHdr->retCode = E_OK;
        }

        pSdMsg->toSend = toSend;

        pSdMsg->entCnt = 0;
        pSdMsg->optCnt = 0;
        SLIST_INIT(&pSdMsg->entLst);
        SLIST_INIT(&pSdMsg->optLst);
    }

    return pSdMsg;
}

/*******************************************************************************
 *
 * servDiscRebootFlagSet - set reboot flag
 *
 * This routine is used to set reboot flag bit in the flags field to the desired
 * value .
 *
 * RETURNS: N/A
 */

LOCAL void servDiscRebootFlagSet(SOMEIP_SD_MESSAGE* pSdMsg, BOOL rebFlag)
{
    if (rebFlag) {
        pSdMsg->flags = (FLAGS)(pSdMsg->flags | SOMEIP_SD_FLAG_REBOOT);
    } else {
        pSdMsg->flags = (FLAGS)(pSdMsg->flags & (~SOMEIP_SD_FLAG_REBOOT));
    }
}

/*******************************************************************************
 *
 * servDiscSessionNodeFind - find session node
 *
 * This routine is used to search session node in the specified list based on the
 * supplied address.
 *
 * RETURNS: N/A
 */

LOCAL SES_NODE* servDiscSessionNodeFind(SES_LST* pLst, ADDR_INFO* pAddr /* destination address */
)
{
    SES_NODE* pSesNode = NULL;
    struct sockaddr* sa;
    struct sockaddr* sb;

    sb = &pAddr->addr;

    SLIST_FOREACH(pSesNode, pLst, node)
    {
        sa = &pSesNode->ses.addr.addr;
        if (sa->sa_family == sb->sa_family) {
            if ((sa->sa_family == AF_INET) && (SOCK_ADDR_IN_ADDR(sa).s_addr == SOCK_ADDR_IN_ADDR(sb).s_addr)) {
                break;
            } else if ((sa->sa_family == AF_INET6)
                && (!memcmp((char*)&(SOCK_ADDR_IN6_ADDR(sa)),
                    (char*)&(SOCK_ADDR_IN6_ADDR(sb)),
                    sizeof(SOCK_ADDR_IN6_ADDR(sa))))) {
                break;
            }
        }
    }

    return pSesNode;
}

/*******************************************************************************
 *
 * servDiscSessionTxGet - get transmission session
 *
 * This routine is used to get the current session id for a specific destination.
 * If the destination address is not already in the list, then create a new entry
 * with initial value SOMEIP_SESSION_ID_INIT (1).
 *
 * RETURNS: pointer to the session structure corresponding to destination address
 * , or NULL if the destination address is new but not able to add it to the
 * monitoring list.
 */

LOCAL SES_NODE* servDiscSessionTxGet(SERVICE_DISCOVERY* pSd, ADDR_INFO* toAddr /* destination address */
)
{
    SES_NODE* pSesNode;

    pSesNode = servDiscSessionNodeFind(&pSd->sesTxLst, toAddr);
    if (pSesNode == NULL) /* first time sending to this target */
    {
        pSesNode = malloc(sizeof(SES_NODE));
        if (pSesNode == NULL) {
            return NULL;
        }

        SLIST_NEXT(pSesNode, node) = NULL;
        pSesNode->ses.addr = *toAddr;
        pSesNode->ses.uSession = SOMEIP_SESSION_ID_INIT;
        pSesNode->ses.uRebootFlag = TRUE;

        SLIST_INSERT_HEAD(&pSd->sesTxLst, pSesNode, node);
    }

    return pSesNode;
}

/*******************************************************************************
 *
 * servDiscSessionTxInc - increment session
 *
 * Increment session for the corresponding destination, separate for each
 * connection type, unicast and multicast.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscSessionTxInc(SERVICE_DISCOVERY* pSd, ADDR_INFO* toAddr /* destination address */
)
{
    SES_NODE* pSesNode;

    pSesNode = servDiscSessionNodeFind(&pSd->sesTxLst, toAddr);
    if (pSesNode != NULL) {
        pSesNode->ses.uSession++;
        if (pSesNode->ses.uSession == 0) /* wrap session and reset reboot */
        {
            pSesNode->ses.uSession = SOMEIP_SESSION_ID_INIT;
            pSesNode->ses.uRebootFlag = FALSE;
        }
    } else /* first time sending to this target */
    {
        pSesNode = malloc(sizeof(SES_NODE));
        if (pSesNode == NULL) {
            return;
        }
        SLIST_NEXT(pSesNode, node) = NULL;
        pSesNode->ses.addr = *toAddr;
        pSesNode->ses.uSession = SOMEIP_SESSION_ID_INIT;
        pSesNode->ses.uRebootFlag = TRUE;

        SLIST_INSERT_HEAD(&pSd->sesTxLst, pSesNode, node);
    }

    return;
}

/*******************************************************************************
 *
 * servDiscRebootDetect - reboot detection of remote address
 *
 * This routine is used to detect reboot of the remote nodes.
 *
 * RETURNS: TRUE if the reboot was detected for the supplied source address,
 * FALSE reboot not detected or the source address can not be added to the
 * monitoring list.
 */

LOCAL BOOL servDiscRebootDetect(SERVICE_DISCOVERY* pSd,
    SOMEIP_SD_MESSAGE* pSdMsg,
    ADDR_INFO* pToAddr /* source address */
)
{
    SES_NODE* pSesNode;
    BOOL uRebootFlag = TRUE;
    BOOL mRebootFlag = TRUE;
    BOOL rebootFlag;
    BOOL oldRebootFlag;
    SESSION uSession = SOMEIP_SESSION_NA;
    SESSION mSession = SOMEIP_SESSION_NA;
    SESSION oldSession;
    ADDR_INFO* fromAddr = pSd->curFromAddr;
    BOOL isMcast = FALSE;
    BOOL rebootDetected = FALSE;

    if (pToAddr->family == AF_INET) {
        isMcast = SOMEIP_ADDR_IPV4_IS_MCAST(ntohl(((struct sockaddr_in*)&pToAddr->addr)->sin_addr.s_addr));
    } else {
        if (IN6_IS_ADDR_MULTICAST(&SOCK_ADDR_IN6_ADDR(&pToAddr->addr))) {
            isMcast = TRUE;
        }
    }

    rebootFlag = SOMEIP_GET_REBOOT_FLAG(pSdMsg->flags);

    if (isMcast) {
        mSession = pSdMsg->pMsg->pHdr->session;
        mRebootFlag = rebootFlag;
    } else {
        uSession = pSdMsg->pMsg->pHdr->session;
        uRebootFlag = rebootFlag;
    }

    pSesNode = servDiscSessionNodeFind(&pSd->sesRxLst, fromAddr);
    if (pSesNode == NULL) /* first time receiving from this sender */
    {
        /* add sender to tracking list */

        pSesNode = malloc(sizeof(SES_NODE));
        if (pSesNode == NULL) {
            return FALSE;
        }
        pSesNode->ses.addr = *fromAddr;
        pSesNode->ses.uSession = uSession;
        pSesNode->ses.uRebootFlag = uRebootFlag;
        pSesNode->ses.mSession = mSession;
        pSesNode->ses.mRebootFlag = mRebootFlag;

        SLIST_INSERT_HEAD(&pSd->sesRxLst, pSesNode, node);
    } else {
        /* reboot flag changed from 0 -> 1 */

        if (rebootFlag && ((isMcast && !pSesNode->ses.mRebootFlag) || (!isMcast && !pSesNode->ses.uRebootFlag))) {
            rebootDetected = TRUE;
        } else /* session restarted while in reboot phase */
        {
            if (isMcast) {
                oldSession = pSesNode->ses.mSession;
                oldRebootFlag = pSesNode->ses.mRebootFlag;
            } else {
                oldSession = pSesNode->ses.uSession;
                oldRebootFlag = pSesNode->ses.uRebootFlag;
            }

            if (oldRebootFlag && rebootFlag && (oldSession >= pSdMsg->pMsg->pHdr->session)) {
                rebootDetected = TRUE;
            }
        }

        if (!rebootDetected) /* update received values */
        {
            if (isMcast) {
                pSesNode->ses.mSession = mSession;
                pSesNode->ses.mRebootFlag = mRebootFlag;
            } else {
                pSesNode->ses.uSession = uSession;
                pSesNode->ses.uRebootFlag = uRebootFlag;
            }
        } else /* reset sender info */
        {
            pSesNode->ses.uSession = SOMEIP_SESSION_NA;
            pSesNode->ses.uRebootFlag = TRUE;
            pSesNode->ses.mSession = SOMEIP_SESSION_NA;
            pSesNode->ses.mRebootFlag = TRUE;
        }
    }

    return rebootDetected;
}

/*******************************************************************************
 *
 * servDiscIsRecentLastOffer - is recent last offer
 *
 * Check if last offer was sent more recent than half of the cyclic offer delay.
 *
 * RETURNS: TRUE if passed time is shorter than half of the main phase period
 * or can not get the timer time (assume time to send), FALSE otherwise.
 */

LOCAL BOOL servDiscIsRecentLastOffer(SERVICE_DISCOVERY* pSd)
{
    uint32_t remain;
    BOOL rc = FALSE;
    ;

    if (timerGetTime(pSd->mainPhaseTimer, &remain) != OK) {
        return TRUE;
    }

    if (remain > (pSd->cycOffDel / 2)) {
        rc = TRUE;
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscProcServEntryFind - process find service entry
 *
 * This routine is used to process the current find entry. If any local offered
 * service instance is matching the find an offer message will be sent back.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscProcServEntryFind(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pSdMsg)
{
    serviceList* pOffList;
    serviceNode* pSn = NULL;
    SERV_LST offLst;
    SD_SERVICE_NODE* pSdSrvNode;
    BOOL isMcast = FALSE;

    /* check if service is offered */

    pOffList = routerManagerGetOfferService(
        (ROUTER_MANAGER*)pSd->pItsApp, pEntry->service, pEntry->instance, pEntry->majVer, pEntry->spec.serv.minVer);

    if ((pSdMsg->flags & SOMEIP_SD_FLAG_UNICAST) != 0) {
        if (!servDiscIsRecentLastOffer(pSd)) {
            isMcast = TRUE;
        }
    } else {
        isMcast = TRUE;
    }

    if (pOffList != NULL) {
        SLIST_FOREACH(pSn, pOffList, node)
        {
            /* send */

            pSdSrvNode = servDiscServNodeNew(pSn);
            if (pSdSrvNode != NULL) {
                SLIST_INIT(&offLst);
                SLIST_INSERT_HEAD(&offLst, pSdSrvNode, node);
                (void)servDiscSendServLst(pSd, &offLst, isMcast);
                free(pSdSrvNode);
            }
        }

        serviceListDestroy(pOffList);
    }
}

/*******************************************************************************
 *
 * servDiscProcServEntryOffer - process offer service entry
 *
 * This routine is used to process the supplied offer entry. The entry and its
 * option is passed to router manager for processing.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscProcServEntryOffer(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pSdMsg)
{
    STATUS rc;
    SERV_ENTRY se;
    OPT_LST optLst;

    if (servDiscMsgGetOpt(pSdMsg, pEntry, &optLst) == NULL) {
        SOMEIP_DBG(SOMEIP_DBG_MSG_RX, "SOME/IP-SD - option not found ...");
        return;
    }

    se.type = pEntry->type;
    se.service = pEntry->service;
    se.instance = pEntry->instance;
    se.idxOp1 = pEntry->idxOp1;
    se.idxOp2 = pEntry->idxOp2;
    se.noOp1 = pEntry->noOp1;
    se.noOp2 = pEntry->noOp2;
    se.majVer = pEntry->majVer;
    se.minVer = pEntry->spec.serv.minVer;
    se.ttl = pEntry->ttl;

    rc = routerManagerSdProcEntryOffer((ROUTER_MANAGER*)pSd->pItsApp, &se, &optLst, pSdMsg->pMsg->pHdr->client);
    servDiscMsgOptListClean(&optLst);

    if (rc != OK) {
        SOMEIP_DBG(SOMEIP_DBG_MSG_RX, "SOME/IP-SD - router manager process offer error");
    }

    return;
}

/*******************************************************************************
 *
 * servDiscProcEvgrEntrySub - process subscribe event group entry
 *
 * This routine is used to process the current subscribe event group entry.
 * If already acknowledged in Router Manager, then send back the ack response to
 * subscriber. Add the SUBSCRIBE ACK event group entry to the message, that will
 * be sent later after all the entries are processed.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscProcEvgrEntrySub(SERVICE_DISCOVERY* pSd,
    ENTRY* pEntry,
    SOMEIP_SD_MESSAGE* pRxMsg,
    SOMEIP_SD_MESSAGE* pTxMsg)
{
    SUBS_STATE subState;
    EVGR_ENTRY ee;
    ENTRY* pEnResp;
    OPT_LST optLst;
    ENTRY_NODE* pEnN;

    /*
     * do not forward to RouterManager SUBSCRIBE_STOP if there is a SUBSCRIBE in
     * the message for the same subscription.
     */

    if ((SUBSCRIBE_EVENTGROUP == pEntry->type) && (SOMEIP_SD_TTL_EXP == pEntry->ttl)) {
        if (servDiscMsgIsAnySub(pSd, pEntry, pRxMsg)) {
            return;
        }
    }

    if (servDiscMsgGetOpt(pRxMsg, pEntry, &optLst) == NULL) {
        SOMEIP_DBG(SOMEIP_DBG_MSG_RX, "SOME/IP-SD - option not found ...");
        return;
    }

    ee.type = pEntry->type;
    ee.service = pEntry->service;
    ee.instance = pEntry->instance;
    ee.idxOp1 = pEntry->idxOp1;
    ee.idxOp2 = pEntry->idxOp2;
    ee.noOp1 = pEntry->noOp1;
    ee.noOp2 = pEntry->noOp2;
    ee.majVer = pEntry->majVer;
    ee.init = pEntry->spec.evgr.init;
    ee.cnt = pEntry->spec.evgr.cnt;
    ee.evgr = pEntry->spec.evgr.evgr;
    ee.ttl = pEntry->ttl;

    subState = routerManagerSdProcEvgrSub((ROUTER_MANAGER*)pSd->pItsApp, &ee, &optLst);

    if ((SUBS_STATE_ACK == subState) || (SUBS_STATE_NACK == subState)) {
        /* add entry to the response message */

        pEnResp = servDiscEntryCopy(pEntry);
        if (NULL == pEnResp) {
            return;
        }
        pEnResp->type = SUBSCRIBE_EVENTGROUP_ACK;
        if (SUBS_STATE_NACK == subState) {
            pEnResp->ttl = SOMEIP_SD_TTL_EXP;
        }

        /* insert event group entry */

        pEnN = servDiscMsgInsEntry(pTxMsg, pEnResp);
        if (NULL == pEnN) {
            servDiscMsgOptListClean(&optLst);
            free(pEnResp);
            return;
        }

        /* insert option */

        (void)servDiscMsgInsOpt(pSd, pTxMsg, &optLst, pEnN);
    }

    servDiscMsgOptListClean(&optLst);

    return;
}

/*******************************************************************************
 *
 * servDiscProcEvgrEntrySubAck - process subscribe ack event group entry
 *
 * This routine is used to process the current subscribe ack event group entry.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscProcEvgrEntrySubAck(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pRxMsg)
{
    EVGR_ENTRY ee;
    OPT_LST optLst;

    if ((servDiscMsgGetOpt(pRxMsg, pEntry, &optLst) == NULL) && (SUBSCRIBE_EVENTGROUP == pEntry->type)) {
        SOMEIP_DBG(SOMEIP_DBG_MSG_RX, "SOME/IP-SD - option not found ...");
        return;
    }

    ee.type = pEntry->type;
    ee.service = pEntry->service;
    ee.instance = pEntry->instance;
    ee.idxOp1 = pEntry->idxOp1;
    ee.idxOp2 = pEntry->idxOp2;
    ee.noOp1 = pEntry->noOp1;
    ee.noOp2 = pEntry->noOp2;
    ee.majVer = pEntry->majVer;
    ee.init = pEntry->spec.evgr.init;
    ee.cnt = pEntry->spec.evgr.cnt;
    ee.evgr = pEntry->spec.evgr.evgr;
    ee.ttl = pEntry->ttl;

    /* subscription state not relevant for ack, no response is expected */

    (void)routerManagerSdProcEvgrSub((ROUTER_MANAGER*)pSd->pItsApp, &ee, &optLst);

    servDiscMsgOptListClean(&optLst);

    return;
}

/*******************************************************************************
 *
 * servDiscMsgOptListClean - clean option list
 *
 * This routine is used clean memory allocated for the option list nodes.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscMsgOptListClean(OPT_LST* pOptLst)
{
    OPTION_NODE* pOpNode;
    OPTION_NODE* pOpNodeDel;

    pOpNode = pOptLst->slh_first;

    while (pOpNode != NULL) {
        pOpNodeDel = pOpNode;
        pOpNode = SLIST_NEXT(pOpNode, node);
        free(pOpNodeDel);
    }
}

/*******************************************************************************
 *
 * servDiscMsgGetOpt - get message option
 *
 * This routine is used to get the option from massage based on supplied index.
 *
 * RETURNS: pointer the option if index in range
 */

LOCAL OPT_LST* servDiscMsgGetOpt(SOMEIP_SD_MESSAGE* pSdMsg, ENTRY* pEntry, OPT_LST* pOptLst)
{
    OPTION_NODE* pOpNode = NULL;
    OPTION_NODE* pOpNodeNew;
    OPTION_NODE* pOpNodeTmp;
    uint32_t idx;

    SLIST_INIT(pOptLst);

    /* loop through options list and build the option list for this entry */

    idx = 0;
    SLIST_FOREACH(pOpNode, &pSdMsg->optLst, node)
    {
        if (IS_MY_OPTION(pEntry, idx)) {
            pOpNodeNew = malloc(sizeof(OPTION_NODE));
            if (pOpNodeNew == NULL) {
                servDiscMsgOptListClean(pOptLst);
                return NULL;
            }
            pOpNodeNew->pOption = pOpNode->pOption;
            SLIST_INSERT_TAIL(pOptLst, pOpNodeTmp, pOpNodeNew, node);
        }
        idx++;
    }
    if (SLIST_EMPTY(pOptLst)) {
        return NULL;
    }

    return pOptLst;
}

/*******************************************************************************
 *
 * servDiscProcServEntry - process service entry
 *
 * Check if TTL is valid and distinguish between offer and find.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscProcServEntry(SERVICE_DISCOVERY* pSd, ENTRY* pEntry, SOMEIP_SD_MESSAGE* pSdMsg)
{
    switch (pEntry->type) {
    case FIND_SERVICE:
        servDiscProcServEntryFind(pSd, pEntry, pSdMsg);
        break;
    case OFFER_SERVICE:
        servDiscProcServEntryOffer(pSd, pEntry, pSdMsg);
        break;
    case UNKNOWN:
    default:
        SOMEIP_DBG(SOMEIP_DBG_MSG_RX,
            "SOME/IP-SD - Unsupported service "
            "entry type [0x%02X]",
            pEntry->type);
    }
}

/*******************************************************************************
 *
 * servDiscProcEvgrEntry - process event group entry
 *
 * Check if TTL is valid and distinguish between subscribe and subscribe ack.
 *
 * RETURNS: N/A
 */

LOCAL void servDiscProcEvgrEntry(SERVICE_DISCOVERY* pSd,
    ENTRY* pEntry,
    SOMEIP_SD_MESSAGE* pRxMsg,
    SOMEIP_SD_MESSAGE* pTxMsg)
{
    switch (pEntry->type) {
    case SUBSCRIBE_EVENTGROUP:
        servDiscProcEvgrEntrySub(pSd, pEntry, pRxMsg, pTxMsg);
        break;
    case SUBSCRIBE_EVENTGROUP_ACK:
        servDiscProcEvgrEntrySubAck(pSd, pEntry, pRxMsg);
        break;
    case UNKNOWN:
    default:
        SOMEIP_DBG(SOMEIP_DBG_MSG_RX,
            "SOME/IP-SD - Unsupported evgr "
            "entry type [0x%02X]",
            pEntry->type);
    }
}

/*******************************************************************************
 *
 * servDiscEntryServDeserial - deserialize service entry specific
 *
 * This routine is used to deserialize service entry fields.
 *
 * RETURNS: TRUE if deserialized, FALSE if any deserialization step fails.
 */

LOCAL BOOL servDiscEntryServDeserial(SOMEIP_SD_MESSAGE* pSdMsg, ENTRY* pEntry)
{
    SOMEIP_SERIAL* pSer;
    BOOL rc = TRUE;

    pSer = pSdMsg->pMsg->pSer;
    rc = pSer->pDes32(pSer, &pEntry->spec.serv.minVer, 1, FALSE);

    return rc;
}

/*******************************************************************************
 *
 * servDiscEntryEvGrDeserial - deserialize event group entry specific
 *
 * This routine is used to deserialize event group entry fields.
 *
 * RETURNS: TRUE if deserialized, FALSE if any deserialization step fails.
 */

LOCAL BOOL servDiscEntryEvGrDeserial(SOMEIP_SD_MESSAGE* pSdMsg, ENTRY* pEntry)
{
    SOMEIP_SERIAL* pSer;
    BOOL rc = TRUE;
    uint32_t val32;

    pSer = pSdMsg->pMsg->pSer;

    rc = pSer->pDes32(pSer, &val32, 1, FALSE);
    pEntry->spec.evgr.init = SD_GET_EVGR_INIT_DATA(val32);
    pEntry->spec.evgr.cnt = SD_GET_EVGR_CNT(val32);
    pEntry->spec.evgr.evgr = SD_GET_EVGR_ID(val32);

    return rc;
}

/*******************************************************************************
 *
 * servDiscEntryDeserial - deserialize entry
 *
 * Deserialize entry common fields, call entry specific deserializer and then add
 * the deserialized entry to the message.
 *
 * RETURNS: TRUE if deserialized completely, FALSE if deserialization fails.
 */

LOCAL BOOL servDiscEntryDeserial(SOMEIP_SD_MESSAGE* pSdMsg)
{
    SOMEIP_SERIAL* pSer;
    BOOL rc = TRUE;
    ENTRY entry;
    ENTRY* pEntry;
    uint8_t noOp;
    ENTRY_NODE* pEntryNodeTmp = NULL;
    ENTRY_NODE* pEntryNode = NULL;

    pSer = pSdMsg->pMsg->pSer;
    noOp = 0;

    /* deserialize common fields */

    rc = rc && pSer->pDes8(pSer, &entry.type, 1);
    rc = rc && pSer->pDes8(pSer, &entry.idxOp1, 1);
    rc = rc && pSer->pDes8(pSer, &entry.idxOp2, 1);
    rc = rc && pSer->pDes8(pSer, &noOp, 1);
    entry.noOp2 = noOp & SOMEIP_SD_NO_OP_MASK;
    entry.noOp1 = noOp >> SOMEIP_SD_NO_OP_SIZE;
    rc = rc && pSer->pDes16(pSer, &entry.service, 1);
    rc = rc && pSer->pDes16(pSer, &entry.instance, 1);
    rc = rc && pSer->pDes8(pSer, &entry.majVer, 1);
    rc = rc && pSer->pDes32(pSer, &entry.ttl, 1, TRUE);

    /* deserialized entry specific fields */

    if (rc) {
        switch (entry.type) {
        case FIND_SERVICE:
        case OFFER_SERVICE:
        case REQUEST_SERVICE:
            rc = rc && servDiscEntryServDeserial(pSdMsg, &entry);
            break;

        case FIND_EVENT_GROUP:
        case PUBLISH_EVENTGROUP:
        case SUBSCRIBE_EVENTGROUP:
        case SUBSCRIBE_EVENTGROUP_ACK:
            rc = rc && servDiscEntryEvGrDeserial(pSdMsg, &entry);
            break;

        default:
            break;
        }
    }

    /* if deserialization successful add it to the message */

    if (rc) {
        pEntry = malloc(sizeof(ENTRY));
        if (pEntry == NULL) {
            return FALSE;
        }
        memcpy(pEntry, &entry, sizeof(ENTRY));

        pEntryNode = malloc(sizeof(ENTRY_NODE));
        if (pEntryNode == NULL) {
            free(pEntry);
            return FALSE;
        }
        SLIST_NEXT(pEntryNode, node) = NULL;
        pEntryNode->pEntry = pEntry;

        SLIST_INSERT_TAIL(&pSdMsg->entLst, pEntryNodeTmp, pEntryNode, node);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscOptionIpv4EpDeserial - deserialize IPv4 endpoint specific option
 *
 * Validate length and deserialize specific fields
 *
 * RETURNS: TRUE if deserialization done, FALSE otherwise.
 */

LOCAL BOOL servDiscOptionIpv4EpDeserial(SOMEIP_SD_MESSAGE* pSdMsg, SOMEIP_OPTION_LEN length, BOOL isMulti)
{
    SOMEIP_SERIAL* pSer;
    OPTION_NODE* pOpNode;
    OPTION_NODE* pOpNodeTmp;
    OPTION* pOption;
    OP_IPV4_6 opIpv4;
    OP_IPV4_6* pOpIpv4;
    uint8_t reserved;
    BOOL rc = TRUE;

    pSer = pSdMsg->pMsg->pSer;
    rc = rc && (length == SOMEIP_SD_OP_IPv4_LEN);
    rc = rc && pSer->pDes32(pSer, &opIpv4.addr4_6.v4.s_addr, 1, FALSE);
    opIpv4.addr4_6.v4.s_addr = ntohl(opIpv4.addr4_6.v4.s_addr);
    rc = rc && pSer->pDes8(pSer, &reserved, 1);
    rc = rc && pSer->pDes8(pSer, &opIpv4.proto, 1);
    rc = rc && pSer->pDes16(pSer, &opIpv4.port, 1);
    opIpv4.type = SD_OP_IP4_ENDPOINT;

    /* validate received protocol */

    if ((opIpv4.proto != SD_L4PROTO_TCP) && (opIpv4.proto != SD_L4PROTO_UDP)) {
        opIpv4.proto = SD_L4PROTO_UNKNONW;
    }

    /* if deserialization successful add it to the message */

    if (rc) {
        pOpIpv4 = malloc(sizeof(OP_IPV4_6));
        if (pOpIpv4 == NULL) {
            return FALSE;
        }
        memcpy(pOpIpv4, &opIpv4, sizeof(OP_IPV4_6));

        pOption = malloc(sizeof(OPTION));
        if (pOption == NULL) {
            free(pOpIpv4);
            return FALSE;
        }
        pOption->pSpec = (void*)pOpIpv4;
        pOption->length = length;
        if (isMulti) {
            pOption->type = SD_OP_IP4_MULTICAST;
        } else {
            pOption->type = SD_OP_IP4_ENDPOINT;
        }

        pOpNode = malloc(sizeof(OPTION_NODE));
        if (pOpNode == NULL) {
            free(pOpIpv4);
            free(pOption);
            return FALSE;
        }
        SLIST_NEXT(pOpNode, node) = NULL;
        pOpNode->pOption = pOption;

        pSdMsg->optCnt++;
        SLIST_INSERT_TAIL(&pSdMsg->optLst, pOpNodeTmp, pOpNode, node);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscOptionIpv6EpDeserial - deserialize IPv6 endpoint specific option
 *
 * Validate length and deserialize specific fields
 *
 * RETURNS: TRUE if deserialization done, FALSE otherwise.
 */

LOCAL BOOL servDiscOptionIpv6EpDeserial(SOMEIP_SD_MESSAGE* pSdMsg, SOMEIP_OPTION_LEN length, BOOL isMulti)
{
    SOMEIP_SERIAL* pSer;
    OPTION_NODE* pOpNode;
    OPTION_NODE* pOpNodeTmp;
    OPTION* pOption;
    OP_IPV4_6 opIpv6;
    OP_IPV4_6* pOpIpv6;
    uint8_t reserved;
    BOOL rc = TRUE;

    pSer = pSdMsg->pMsg->pSer;
    rc = rc && (length == SOMEIP_SD_OP_IPv6_LEN);
    rc = rc && pSer->pDesStr(pSer, (uint8_t*)&opIpv6.addr4_6.v6, sizeof(opIpv6.addr4_6.v6));
    rc = rc && pSer->pDes8(pSer, &reserved, 1);
    rc = rc && pSer->pDes8(pSer, &opIpv6.proto, 1);
    rc = rc && pSer->pDes16(pSer, &opIpv6.port, 1);
    opIpv6.type = SD_OP_IP6_ENDPOINT;

    /* validate received protocol */

    if ((opIpv6.proto != SD_L4PROTO_TCP) && (opIpv6.proto != SD_L4PROTO_UDP)) {
        opIpv6.proto = SD_L4PROTO_UNKNONW;
    }

    /* if deserialization successful add it to the message */

    if (rc) {
        pOpIpv6 = malloc(sizeof(OP_IPV4_6));
        if (pOpIpv6 == NULL) {
            return FALSE;
        }
        memcpy(pOpIpv6, &opIpv6, sizeof(OP_IPV4_6));

        pOption = malloc(sizeof(OPTION));
        if (pOption == NULL) {
            free(pOpIpv6);
            return FALSE;
        }
        pOption->pSpec = (void*)pOpIpv6;
        pOption->length = length;
        if (isMulti) {
            pOption->type = SD_OP_IP6_MULTICAST;
        } else {
            pOption->type = SD_OP_IP6_ENDPOINT;
        }

        pOpNode = malloc(sizeof(OPTION_NODE));
        if (pOpNode == NULL) {
            free(pOpIpv6);
            free(pOption);
            return FALSE;
        }
        SLIST_NEXT(pOpNode, node) = NULL;
        pOpNode->pOption = pOption;

        SLIST_INSERT_TAIL(&pSdMsg->optLst, pOpNodeTmp, pOpNode, node);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscOptionDeserial - deserialize option
 *
 * Check type and deserialize accordingly.
 *
 * RETURNS: TRUE if deserialized successfully, FALSE otherwise.
 */

LOCAL BOOL servDiscOptionDeserial(SOMEIP_SD_MESSAGE* pSdMsg)
{
    SOMEIP_SERIAL* pSer;
    SD_OPTION_TYPE type;
    uint8_t reserved = 0;
    uint16_t length = 0;
    BOOL rc = TRUE;

    pSer = pSdMsg->pMsg->pSer;
    rc = rc && pSer->pDes16(pSer, &length, 1);
    rc = rc && pSer->pDes8(pSer, &type, 1);
    rc = rc && pSer->pDes8(pSer, &reserved, 1);
    if (rc) {
        switch (type) {
        case SD_OP_CONFIGURATION:
            break;
        case SD_OP_LOAD_BALANCING:
            break;
        case SD_OP_PROTECTION:
            break;
        case SD_OP_IP4_ENDPOINT:
            servDiscOptionIpv4EpDeserial(pSdMsg, length, FALSE);
            break;
        case SD_OP_IP6_ENDPOINT:
            (void)servDiscOptionIpv6EpDeserial(pSdMsg, length, FALSE);
            break;
        case SD_OP_IP4_MULTICAST:
            servDiscOptionIpv4EpDeserial(pSdMsg, length, TRUE);
            break;
        case SD_OP_IP6_MULTICAST:
            (void)servDiscOptionIpv6EpDeserial(pSdMsg, length, TRUE);
            break;
        default:
            break;
        }
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscMsgDeserialize - deserialize message
 *
 * Deserialize received message content, passing through entries and options and
 * adding them to the lists of the message.
 *
 * RETURNS: TRUE if deserialization with success, FALSE otherwise
 */

LOCAL BOOL servDiscMsgDeserialize(SOMEIP_SD_MESSAGE* pSdMsg)
{
    SOMEIP_SERIAL* pSer;
    uint32_t res;
    uint32_t entsLen;
    uint32_t optsLen;
    uint32_t entsStart;
    uint32_t optsStart = 0;
    BOOL rc = TRUE;

    pSer = pSdMsg->pMsg->pSer;

    /* deserialize header */

    rc = rc && someipMessageHeaderDeserial(pSdMsg->pMsg);

    /* deserialize flags and reserved */

    rc = rc && pSer->pDes8(pSer, &pSdMsg->flags, 1);
    rc = rc && pSer->pDes32(pSer, &res, 1, TRUE);

    /* deserialize entries length */
    entsLen = 0;
    optsLen = 0;
    rc = rc && pSer->pDes32(pSer, &entsLen, 1, FALSE);
    entsStart = (uint32_t)pSer->pos;
    pSer->pos = entsStart + entsLen;

    /* deserialize options length if any */

    if (pSer->pDes32(pSer, &optsLen, 1, FALSE)) {
        optsStart = (uint32_t)pSer->pos;
    } else {
        rc = FALSE;
    }

    /* deserialize entries */

    pSer->pos = entsStart;
    while ((pSer->pos < (pSer->size - 1)) && (pSer->pos) < (entsStart + entsLen)) {
        rc = rc && servDiscEntryDeserial(pSdMsg);
    }

    /* deserialize options if any */

    if (optsStart == 0) {
        return TRUE;
    }

    pSer->pos = optsStart;
    while ((pSer->pos < (pSer->size - 1)) && (pSer->pos < (optsStart + optsLen))) {
        rc = rc && servDiscOptionDeserial(pSdMsg);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscMsgEntryListCleanup - cleanup the entry list
 *
 * List cleanup:
 * - remove list's node
 * - free specific allocated memory
 * - clean the list
 *
 * RETURNS: N/A
 */

LOCAL void servDiscMsgEntryListCleanup(SOMEIP_SD_MESSAGE* pSdMsg)
{
    ENTRY_NODE* pEntryNode;
    ENTRY_NODE* pEntryNodePrev;

    pEntryNode = SLIST_FIRST(&pSdMsg->entLst);
    while (pEntryNode != NULL) {
        /* no need to remove nodes from list, just free reinit list */

        if (pEntryNode->pEntry != NULL) {
            free(pEntryNode->pEntry);
        }
        pEntryNodePrev = pEntryNode;
        pEntryNode = SLIST_NEXT(pEntryNode, node); /* handle next node */
        free(pEntryNodePrev); /* now free previous */
    }
    SLIST_INIT(&pSdMsg->entLst);
}

/*******************************************************************************
 *
 * servDiscMsgOptionListCleanup - cleanup the entry list
 *
 * List cleanup:
 * - remove list's node
 * - free specific allocated memory
 * - clean the list
 *
 * RETURNS: N/A
 */

LOCAL void servDiscMsgOptionListCleanup(SOMEIP_SD_MESSAGE* pSdMsg)
{
    OPTION_NODE* pOptNode;
    OPTION_NODE* pOptNodePrev;

    pOptNode = SLIST_FIRST(&pSdMsg->optLst);
    while (pOptNode != NULL) {
        /* no need to remove nodes from list, just free reinit list */

        if (pOptNode->pOption != NULL) {
            if (pOptNode->pOption->pSpec != NULL) {
                free(pOptNode->pOption->pSpec);
            }
            free(pOptNode->pOption);
        }
        pOptNodePrev = pOptNode;
        pOptNode = SLIST_NEXT(pOptNodePrev, node); /* handle next node */
        free(pOptNodePrev); /* now free previous */
    }
    SLIST_INIT(&pSdMsg->optLst);
}

/*******************************************************************************
 *
 * servDiscEvgrSubscribe - SD subscribe
 *
 * This routine is used to send subscribe event entries
 *
 * RETURNS: status reported by servDiscSendEvgr().
 */

STATUS servDiscEvgrSubscribe(SERVICE_DISCOVERY* pSd, EVGR_ENTRY* pEe, OPT_LST* pOptLst, serviceNode* pSnOff)
{
    SOMEIP_DBG(SOMEIP_DBG_MSG_TX, "SOME/IP-SD - send event group");
    return servDiscSendEvg(pSd, pEe, pOptLst, pSnOff);
}

/*******************************************************************************
 *
 * servDiscGetEpAddr - get endpoint address info
 *
 * This is routine is used to get the remote address from the specified options
 * list.
 *
 * RETURNS: STATUS
 * - OK - remote address found on list
 * - ERROR - no IP option found on list or can not get address info
 */

LOCAL STATUS servDiscGetRemEpAddr(OPT_LST* pOptLst, ADDR_INFO* pAddr)
{
    char address[INET6_ADDRSTRLEN];
    OPTION* pOp;
    OPTION_NODE* pOpN = NULL;
    OP_IPV4_6* pOpIp;

    SLIST_FOREACH(pOpN, pOptLst, node)
    {
        if (pOpN->pOption->type == SD_OP_IP4_ENDPOINT) {
            pOp = pOpN->pOption;
            pOpIp = (OP_IPV4_6*)pOp->pSpec;
            inet_ntop(AF_INET, &pOpIp->addr4_6.v4.s_addr, address, sizeof(address));
            break;
        } else if (pOpN->pOption->type == SD_OP_IP6_ENDPOINT) {
            pOp = pOpN->pOption;
            pOpIp = (OP_IPV4_6*)pOp->pSpec;
            inet_ntop(AF_INET6, &pOpIp->addr4_6.v6.s6_addr, address, sizeof(address));
            break;
        }
    }

    if (NULL == pOpN) {
        return ERROR;
    }

    if (someipGetAddrInfo(address, pOpIp->port, 0, pAddr) != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "Could not create addrinfo for udp/tcp server endpoint.");
        return ERROR;
    }

    return OK;
}

/*******************************************************************************
 *
 * servDiscMsgInsEntry - insert entry into message
 *
 * Use this routine to add a generic entry into message to be sent. The list is
 * parsed to serialize information before sending message on the network.
 *
 * RETURNS:
 * - pointer to the entry node if successfully added
 * - NULL - can not allocate memory entry list node
 */

LOCAL ENTRY_NODE* servDiscMsgInsEntry(SOMEIP_SD_MESSAGE* pMsg, ENTRY* pEn)
{
    ENTRY_NODE* pEnN;
    ENTRY_NODE* pEnNTmp;

    pEnN = malloc(sizeof(ENTRY_NODE));
    if (pEnN == NULL) {
        return NULL;
    }
    SLIST_NEXT(pEnN, node) = NULL;
    pEnN->pEntry = pEn;

    SLIST_INSERT_TAIL(&pMsg->entLst, pEnNTmp, pEnN, node);
    if (0 == pMsg->entCnt) /* first entry: add entries length field */
    {
        pMsg->pMsg->pHdr->length += SOMEIP_SD_ENTRY_LENGTH_SIZE;
        pMsg->pMsg->pHdr->length += SOMEIP_SD_OPTION_LENGTH_SIZE;
    }
    pMsg->pMsg->pHdr->length += SOMEIP_SD_ENTRY_SIZE;
    pMsg->entCnt++;

    return pEnN;
}

/*******************************************************************************
 *
 * servDiscEntryCopy - create a copy of the entry
 *
 * Use this routine to create a copy of the specified entry. It will allocate
 * memory and copy the content. The entry can be used to be added into a list.
 *
 * RETURNS:
 * - pointer to the entry copy if successfully created
 * - NULL - can not allocate memory
 */

LOCAL ENTRY* servDiscEntryCopy(ENTRY* pEn)
{
    ENTRY* pEnCp;

    pEnCp = malloc(sizeof(ENTRY));
    if (NULL == pEnCp) {
        return NULL;
    }
    memcpy(pEnCp, pEn, sizeof(ENTRY));
    pEnCp->idxOp1 = 0;
    pEnCp->idxOp2 = 0;
    pEnCp->noOp1 = 0;
    pEnCp->noOp2 = 0;

    return pEnCp;
}

/*******************************************************************************
 *
 * servDiscMsgInsServEn - insert service entry into message
 *
 * Use this routine to add a service entry into message to be sent. The list is
 * parsed to serialize information before sending message on the network.
 *
 * RETURNS:
 * - pointer to the entry node if successfully added
 * - NULL - can not allocate memory either for entry or entry list node
 */

LOCAL ENTRY_NODE* servDiscMsgInsServEn(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, SD_SERVICE_NODE* pSdSn)
{
    serviceNode* pSn;
    ENTRY* pEn;
    ENTRY_NODE* pEnN;

    pSn = pSdSn->pSn;

    pEn = malloc(sizeof(ENTRY));
    if (pEn == NULL) {
        return NULL;
    }

    pEn->type = pSn->s.type;
    pEn->idxOp1 = 0; /* update when insert options to the message */
    pEn->idxOp2 = 0; /* update when insert options to the message */
    pEn->noOp1 = 0;
    pEn->noOp2 = 0;
    pEn->service = pSn->s.service;
    pEn->instance = pSn->s.instance;
    pEn->majVer = pSn->s.majVer;
    pEn->ttl = pSn->s.ttl;
    pEn->spec.serv.minVer = pSn->s.minVer;

    pEnN = servDiscMsgInsEntry(pMsg, pEn);
    if (pEnN == NULL) {
        free(pEn);
        return NULL;
    }
    return pEnN;
}

/*******************************************************************************
 *
 * servDiscMsgInsEvgrEn - insert event group entry into message
 *
 * Use this routine to add a service entry into message to be sent. The list is
 * parsed to serialize information before sending message on the network.
 *
 * RETURNS:
 * - pointer to the entry node if successfully added
 * - NULL - can not allocate memory either for entry or entry list node
 */

LOCAL ENTRY_NODE* servDiscMsgInsEvgrEn(SOMEIP_SD_MESSAGE* pMsg, EVGR_ENTRY* pEe)
{
    ENTRY* pEn;
    ENTRY_NODE* pEnN;

    pEn = malloc(sizeof(ENTRY));
    if (pEn == NULL) {
        return NULL;
    }

    pEn->type = pEe->type;
    pEn->idxOp1 = 0; /* update when insert options to the message */
    pEn->idxOp2 = 0; /* update when insert options to the message */
    pEn->noOp1 = 0;
    pEn->noOp2 = 0;
    pEn->service = pEe->service;
    pEn->instance = pEe->instance;
    pEn->majVer = pEe->majVer;
    pEn->ttl = pEe->ttl;
    pEn->spec.evgr.init = pEe->init;
    pEn->spec.evgr.cnt = pEe->cnt;
    pEn->spec.evgr.evgr = pEe->evgr;

    pEnN = servDiscMsgInsEntry(pMsg, pEn);
    if (pEnN == NULL) {
        free(pEn);
        return NULL;
    }
    return pEnN;
}

/*******************************************************************************
 *
 * servDiscMsgInsOpt - insert specified options from list
 *
 * Use this routine to add to the message all options found in the specified list
 * for the specified entry.
 * The list is parsed to serialize information before sending message on the
 * network.
 *
 * RETURNS:
 * - OK - options of the service successfully added to the message
 * - ERROR - can not allocate memory for any of the option or option node in list
 */

LOCAL STATUS servDiscMsgInsOpt(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, OPT_LST* pOptLst, ENTRY_NODE* pEnN)
{
    OPTION_NODE* pSOpN = NULL; /* service option node */
    OPTION_NODE* pOpN;
    OPTION_NODE* pOpNTmp;
    size_t sz;
    BOOL firstOp;

    (void)pSd;

    firstOp = TRUE;
    SLIST_FOREACH(pSOpN, pOptLst, node)
    {
        /* for SUBSCRIBE ACK no need to send back the acked unicast endpoint */

        if ((SUBSCRIBE_EVENTGROUP_ACK == pEnN->pEntry->type)
            && ((SD_OP_IP4_ENDPOINT == pSOpN->pOption->type) || (SD_OP_IP6_ENDPOINT == pSOpN->pOption->type))) {
            continue;
        }

        /* common options fields */

        pOpN = malloc(sizeof(OPTION_NODE));
        if (NULL == pOpN) {
            return ERROR;
        }
        pOpN->pOption = malloc(sizeof(OPTION));
        if (NULL == pOpN->pOption) {
            free(pOpN);
            return ERROR;
        }

        switch (pSOpN->pOption->type) {
        case (SD_OP_IP4_ENDPOINT):
        case (SD_OP_IP6_ENDPOINT):
        case (SD_OP_IP4_MULTICAST):
        case (SD_OP_IP6_MULTICAST):
            sz = sizeof(OP_IPV4_6);
            break;
        case (SD_OP_CONFIGURATION):
            sz = sizeof(OP_CONFIG);
            break;
        default:
            sz = 0;
            break;
        }

        pOpN->pOption->pSpec = malloc(sz);
        if (NULL == pOpN->pOption->pSpec) {
            free(pOpN->pOption);
            free(pOpN);
            return ERROR;
        }

        memcpy(pOpN->pOption->pSpec, pSOpN->pOption->pSpec, sz);
        pOpN->pOption->length = pSOpN->pOption->length;
        pOpN->pOption->type = pSOpN->pOption->type;

        SLIST_INSERT_TAIL(&pMsg->optLst, pOpNTmp, pOpN, node);

        /* update message length */

        pMsg->pMsg->pHdr->length += SOMEIP_SD_OPTION_HEADER_SIZE + pOpN->pOption->length;

        /* update service entry reference to option */

        if (firstOp) {
            pEnN->pEntry->idxOp1 = (SD_OP_IDX)pMsg->optCnt;
            firstOp = FALSE;
        }

        pEnN->pEntry->noOp1++;
        pMsg->optCnt++;
    }

    return OK;
}

/*******************************************************************************
 *
 * servDiscMsgInsServOpt - insert service option into message
 *
 * Use this routine to add all options of the specified service entry to message
 * options list. The list is parsed to serialize information before sending
 * message on the network.
 *
 * RETURNS:
 * - OK - options of the service successfully added to the message
 * - ERROR - can not allocate memory for any of the option or option node in list
 */

LOCAL STATUS servDiscMsgInsServOpt(SERVICE_DISCOVERY* pSd,
    SOMEIP_SD_MESSAGE* pMsg,
    SD_SERVICE_NODE* pSdSn,
    ENTRY_NODE* pEnN)
{
    serviceNode* pSn;

    pSn = pSdSn->pSn;
    return servDiscMsgInsOpt(pSd, pMsg, &pSn->sdOptLst, pEnN);
}

/*******************************************************************************
 *
 * servDiscMsgAddServ - add services to the message
 *
 * Use this routine to add all service from the list to the message to be sent on
 * the network. Service entries and options are added to separate lists inside
 * the message.
 *
 * RETURNS:
 * - OK - service added successfully the message
 * - ERROR - can not add either one service entry or any of its options
 */

LOCAL STATUS servDiscMsgAddServ(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, SERV_LST* pServLst)
{
    SD_SERVICE_NODE* pSdSn = NULL;
    ENTRY_NODE* pEnN;

    SLIST_FOREACH(pSdSn, pServLst, node)
    {
        /* insert service entry */

        pEnN = servDiscMsgInsServEn(pSd, pMsg, pSdSn);
        if (NULL == pEnN) {
            return ERROR;
        }

        /* insert option */

        if (OK != servDiscMsgInsServOpt(pSd, pMsg, pSdSn, pEnN)) {
            return ERROR;
        }
    }

    return OK;
}

/*******************************************************************************
 *
 * servDiscSendServLst - send service list
 *
 * Use this routine to service entries specified in the service list. Create a
 * message to be sent, populate with service entries from the service list and
 * their options, serialize and send on the network.
 *
 * RETURNS:
 * - OK - message successfully sent on the network
 * - ERROR - can not create message, can not add services to the message or can
 * not serilize and send.
 */

LOCAL STATUS servDiscSendServLst(SERVICE_DISCOVERY* pSd, SERV_LST* pServLst, BOOL isMcast)
{
    SOMEIP_SD_MESSAGE* pMsg;
    STATUS rc;

    if (SLIST_EMPTY(pServLst)) /* nothing to be sent, just return OK */
    {
        return OK;
    }

    pMsg = servDiscMsgCreate(pSd, TRUE); /* PRS_SOMEIPSD_00252 */
    if (pMsg == NULL) {
        return ERROR;
    }

    rc = servDiscMsgAddServ(pSd, pMsg, pServLst);
    if (OK != rc) {
        servDiscSdMessageDelete(pMsg);
        return ERROR;
    }

    rc = servDiscSerSend(pSd, pMsg, isMcast, NULL);

    servDiscSdMessageDelete(pMsg);

    return rc;
}

/*******************************************************************************
 *
 * servDiscEntrySerial - serialize entries
 *
 * Use this routine to serialize the entries list from the message.
 *
 * RETURNS:
 * - TRUE - entries successfully serialized
 * - ERROR - error occurred while serializing one of the fields
 */

LOCAL BOOL servDiscEntrySerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg)
{
    BOOL bRc;
    uint32_t val32;
    uint8_t val8;
    SOMEIP_SERIAL* pSer;
    ENTRY_NODE* pEnN = NULL;

    (void)pSd;

    pSer = pMsg->pMsg->pSer;
    bRc = TRUE;
    SLIST_FOREACH(pEnN, &pMsg->entLst, node)
    {
        bRc &= pSer->pSer8(pSer, &pEnN->pEntry->type, 1);
        bRc &= pSer->pSer8(pSer, &pEnN->pEntry->idxOp1, 1);
        bRc &= pSer->pSer8(pSer, &pEnN->pEntry->idxOp2, 1);
        val8 = (uint8_t)((pEnN->pEntry->noOp1 << SOMEIP_SD_NO_OP_SIZE) | (pEnN->pEntry->noOp2 & SOMEIP_SD_NO_OP_MASK));
        bRc &= pSer->pSer8(pSer, &val8, 1);
        bRc &= pSer->pSer16(pSer, &pEnN->pEntry->service, 1);
        bRc &= pSer->pSer16(pSer, &pEnN->pEntry->instance, 1);
        bRc &= pSer->pSer8(pSer, &pEnN->pEntry->majVer, 1);
        bRc &= pSer->pSer32(pSer, &pEnN->pEntry->ttl, 1, TRUE);

        switch (pEnN->pEntry->type) {
        case OFFER_SERVICE:
        case FIND_SERVICE:
            bRc &= pSer->pSer32(pSer, &pEnN->pEntry->spec.serv.minVer, 1, FALSE);
            break;
        case SUBSCRIBE_EVENTGROUP:
        case SUBSCRIBE_EVENTGROUP_ACK:
            val32 = SD_SET_EVGR_INIT_DATA(pEnN->pEntry->spec.evgr.init) | SD_SET_EVGR_CNT(pEnN->pEntry->spec.evgr.cnt)
                | SD_SET_EVGR_ID(pEnN->pEntry->spec.evgr.evgr);
            bRc &= pSer->pSer32(pSer, &val32, 1, FALSE);
            break;
        default:
            break;
        }
    }
    return bRc;
}

/*******************************************************************************
 *
 * servDiscOptionIpSerial - serialize IP endpoint option
 *
 * Use this routine to serialize the specified IP endpoint option (IPv4/IPv6,
 * unicast/multicast).
 *
 * RETURNS:
 * - TRUE - option successfully serialized
 * - ERROR - error occurred while serializing one of the fields
 */

LOCAL BOOL servDiscOptionIpSerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, OPTION_NODE* pOpN)
{
    BOOL bRc;
    uint32_t val32;
    uint8_t val8;
    OP_IPV4_6* pOpIpv4_6;
    SOMEIP_SERIAL* pSer;

    (void)pSd;

    pSer = pMsg->pMsg->pSer;
    pOpIpv4_6 = (OP_IPV4_6*)(pOpN->pOption->pSpec);
    bRc = TRUE;
    if ((pOpN->pOption->type == SD_OP_IP4_ENDPOINT) || (pOpN->pOption->type == SD_OP_IP4_MULTICAST)) {
        val32 = htonl(pOpIpv4_6->addr4_6.v4.s_addr);
        bRc &= pSer->pSer32(pSer, &val32, 1, FALSE);
    } else /* SD_OP_IP6_ENDPOINT || SD_OP_IP4_MULTICAST */
    {
        bRc &= pSer->pSerStr(pSer, (uint8_t*)&pOpIpv4_6->addr4_6.v6, SOMEIP_IPV6_ADDR_SIZE);
    }
    val8 = 0;
    bRc &= pSer->pSer8(pSer, &val8, 1); /* reserved */
    bRc &= pSer->pSer8(pSer, &pOpIpv4_6->proto, 1);
    bRc &= pSer->pSer16(pSer, &pOpIpv4_6->port, 1);

    return bRc;
}

/*******************************************************************************
 *
 * servDiscOptionCfgSerial - serialize config options
 *
 * Use this routine to serialize the options list from the message.
 *
 * RETURNS:
 * - TRUE - options successfully serialized
 * - ERROR - error occurred while serializing one of the fields
 */

LOCAL BOOL servDiscOptionCfgSerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, OPTION_NODE* pOpN)
{
    BOOL bRc;
    OP_CONFIG* pOpCfg;
    uint8_t cfgStr[SD_CFG_STR_LEN] = "";
    SOMEIP_SERIAL* pSer;
    uint8_t cfgLen;

    (void)pSd;

    pSer = pMsg->pMsg->pSer;
    pOpCfg = (OP_CONFIG*)(pOpN->pOption->pSpec);

    /* Configuration string */

    strcat((char*)cfgStr, pOpCfg->key);
    strcat((char*)cfgStr, SOMEIP_SD_EQUAL_STR);
    strcat((char*)cfgStr, pOpCfg->value);
    cfgLen = (uint8_t)strlen((char*)cfgStr);

    /* 1 byte contains Configuration string length */

    bRc = pSer->pSer8(pSer, &cfgLen, 1);

    /* config string */

    bRc &= pSer->pSerStr(pSer, cfgStr, cfgLen);

    /* last len 0x0 PRS_SOMEIPSD_00279 */

    cfgLen = 0;
    bRc &= pSer->pSer8(pSer, &cfgLen, 1);

    return bRc;
}

/*******************************************************************************
 *
 * servDiscOptionSerial - serialize options
 *
 * Use this routine to serialize the options list from the message.
 *
 * RETURNS:
 * - TRUE - options successfully serialized
 * - ERROR - error occurred while serializing one of the fields
 */

LOCAL BOOL servDiscOptionSerial(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg)
{
    BOOL bRc;
    uint8_t val8;
    SOMEIP_SERIAL* pSer;
    OPTION_NODE* pOpN = NULL;

    pSer = pMsg->pMsg->pSer;
    bRc = TRUE;
    SLIST_FOREACH(pOpN, &pMsg->optLst, node)
    {
        bRc &= pSer->pSer16(pSer, &pOpN->pOption->length, 1);
        bRc &= pSer->pSer8(pSer, &pOpN->pOption->type, 1);
        val8 = 0;
        bRc &= pSer->pSer8(pSer, &val8, 1); /* reserved */

        switch (pOpN->pOption->type) {
        case SD_OP_IP4_ENDPOINT: /* PRS_SOMEIPSD_00307 */
        case SD_OP_IP4_MULTICAST:
        case SD_OP_IP6_ENDPOINT:
        case SD_OP_IP6_MULTICAST:
            bRc &= servDiscOptionIpSerial(pSd, pMsg, pOpN);
            break;
        case SD_OP_CONFIGURATION:
            bRc &= servDiscOptionCfgSerial(pSd, pMsg, pOpN);
            break;
        case SD_OP_LOAD_BALANCING:
        case SD_OP_PROTECTION:
        default:
            break;
        }
    }

    return bRc;
}

/*******************************************************************************
 *
 * servDiscMsgSerialize - serialize message
 *
 * Serialize the supplied message. The list of entries and options are built in
 * advance.
 *
 * RETURNS:
 * - OK - message successfully sent on the network
 * - ERROR - can not create message, can not add services to the message or can
 * not serilize and send.
 */

LOCAL BOOL servDiscMsgSerialize(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg)
{
    BOOL bRc;
    SOMEIP_SERIAL* pSer;
    uint32_t val32;
    OPTION_NODE* pOpN = NULL;

    pSer = pMsg->pMsg->pSer;

    bRc = someipMessageHeaderSerial(pMsg->pMsg); /* serialize header */

    /* serialize flags PRS_SOMEIPSD_00253 */

    bRc &= pSer->pSer8(pSer, &pMsg->flags, 1);
    val32 = 0;
    bRc &= pSer->pSer32(pSer, &val32, 1, TRUE); /* PRS_SOMEIPSD_00261 */

    /* serialize entries length PRS_SOMEIPSD_00265 */

    val32 = SOMEIP_SD_ENTRY_SIZE * pMsg->entCnt;
    bRc &= pSer->pSer32(pSer, &val32, 1, FALSE);

    /* serialize entries PRS_SOMEIPSD_00262 */

    bRc &= servDiscEntrySerial(pSd, pMsg);

    /* serialize options length PRS_SOMEIPSD_00265 */

    val32 = 0;
    SLIST_FOREACH(pOpN, &pMsg->optLst, node)
    {
        val32 += pOpN->pOption->length + SOMEIP_SD_OPTION_HEADER_SIZE;
    }
    bRc &= pSer->pSer32(pSer, &val32, 1, FALSE);

    /* serialize options PRS_SOMEIPSD_00264 */

    bRc &= servDiscOptionSerial(pSd, pMsg);

    return bRc;
}

/*******************************************************************************
 *
 * servDiscSerSend - serialize and send service list
 *
 * Use this routine to send service entries specified in the service list. Create
 * a message to be sent, populate with service entries from the service list and
 * their options, serialize and send on the network.
 *
 * RETURNS:
 * - OK - message successfully sent on the network
 * - ERROR - can not create message, can not add services to the message or can
 * not serialize and send.
 */

LOCAL STATUS servDiscSerSend(SERVICE_DISCOVERY* pSd, SOMEIP_SD_MESSAGE* pMsg, BOOL isMcast, ADDR_INFO* pTgtAddr)
{
    STATUS rc;
    BOOL bRc;
    ROUTER_MANAGER* pRm;
    ADDR_INFO* pToAddr; /* destination address */
    SES_NODE* pSes;
    UDP_SRV_EPOINT* pSdSrvEp;
    char addrStr[SOMEIP_IP_ADR_STR_LEN] = {0};
    struct sockaddr_in* pSockAddr;

    pRm = (ROUTER_MANAGER*)pSd->pItsApp;
    if (isMcast) {
        pSdSrvEp = pRm->pSdSrvEpM;
        pToAddr = &pRm->pSdSrvEpM->mAddr;
    } else {
        pSdSrvEp = pRm->pSdSrvEpU;
        if (NULL != pTgtAddr) {
            pToAddr = pTgtAddr;
        } else {
            pToAddr = pSd->curFromAddr;
        }
    }

    pSockAddr = (struct sockaddr_in*)&pToAddr->addr;
    pSockAddr->sin_port = htons(pSd->pCfg->sdPort);

    /* handle the session ID and reboot flag */

    pSes = servDiscSessionTxGet(pSd, pToAddr);
    if (pSes != NULL) {
        pMsg->pMsg->pHdr->session = pSes->ses.uSession;
        servDiscRebootFlagSet(pMsg, pSes->ses.uRebootFlag);
    }

    bRc = servDiscMsgSerialize(pSd, pMsg);

    pSdSrvEp->pToAddr = pToAddr;
    rc = ERROR;
    if (bRc) {
        rc = udpServerEndpointSend(pSdSrvEp, pMsg->pMsg->pSer->pData, pMsg->pMsg->pSer->pos);
    }

    (void)someipGetIpStr(&pToAddr->addr, addrStr, SOMEIP_IP_ADR_STR_LEN);
    SOMEIP_DBG(SOMEIP_DBG_MSG_TX, "SOME/IP-SD - message sent to [%s] rc [%d]", addrStr, rc);

    if (rc == OK) {
        servDiscSessionTxInc(pSd, pToAddr);
    }

    return rc;
}

/*******************************************************************************
 *
 * servDiscMsgRespCreate - create SD response message
 *
 * Use this routine to create response message for the SD processed message on the
 * receiving path.
 *
 * RETURNS:
 * - pointer to the created message
 * - NULL - can not create message.
 */

LOCAL SOMEIP_SD_MESSAGE* servDiscMsgRespCreate(SERVICE_DISCOVERY* pSd)
{
    SOMEIP_SD_MESSAGE* pTxMsg;

    pTxMsg = servDiscMsgCreate(pSd, TRUE); /* PRS_SOMEIPSD_00252 */

    return pTxMsg;
}

/*******************************************************************************
 *
 * servDiscSendEvg - send service list
 *
 * Use this routine to send the specified event group entry. Create a message to
 * be sent, populate with entry and its options, serialize and send on the
 * network.
 *
 * RETURNS:
 * - OK - message successfully sent on the network
 * - ERROR - can not create message, can not add event group entry  to the
 * message or can not serialize and send.
 */

LOCAL STATUS servDiscSendEvg(SERVICE_DISCOVERY* pSd, EVGR_ENTRY* pEe, OPT_LST* pOptLst, serviceNode* pSnOff)
{
    SOMEIP_SD_MESSAGE* pMsg;
    ENTRY_NODE* pEnN;
    STATUS rc;
    ADDR_INFO tgtAddr;
    OPT_LST* pTgtOptLst;

    /*
     * when sending subscribe to a remote offered service, then target address
     * should be its address
     */

    if (SD_EN_SUB_EVGRP == pEe->type) {
        pTgtOptLst = &pSnOff->sdOptLst;
    } else {
        pTgtOptLst = pOptLst;
    }
    rc = servDiscGetRemEpAddr(pTgtOptLst, &tgtAddr);
    if (OK != rc) {
        return rc;
    }

    pMsg = servDiscMsgCreate(pSd, TRUE); /* PRS_SOMEIPSD_00252 */
    if (pMsg == NULL) {
        return ERROR;
    }

    /* insert event group entry */

    pEnN = servDiscMsgInsEvgrEn(pMsg, pEe);
    if (NULL == pEnN) {
        servDiscSdMessageDelete(pMsg);
        return ERROR;
    }

    /* insert option */

    if (OK != servDiscMsgInsOpt(pSd, pMsg, pOptLst, pEnN)) {
        servDiscSdMessageDelete(pMsg);
        return ERROR;
    }

    rc = servDiscSerSend(pSd, pMsg, FALSE, &tgtAddr);

    servDiscSdMessageDelete(pMsg);

    return rc;
}

/*******************************************************************************
 *
 * servDiscMsgIsAnySub - is any subscription for current stop subscription
 *
 * Use this routine to check if the container message has any subscription for
 * the specified stop subscription.
 *
 * RETURNS: TRUE subscription found, FALSE not found.
 */

LOCAL BOOL servDiscMsgIsAnySub(SERVICE_DISCOVERY* pSd, ENTRY* pEn, SOMEIP_SD_MESSAGE* pRxMsg)
{
    ENTRY_NODE* pEnn = NULL;
    ENTRY* pEnIt;

    (void)pSd;

    /* loop through the entries and check if there is any matching entry */

    SLIST_FOREACH(pEnn, &pRxMsg->entLst, node)
    {
        pEnIt = pEnn->pEntry;
        if ((pEnIt->type == pEn->type) && (SOMEIP_SD_TTL_EXP != pEnIt->ttl) && (pEnIt->service == pEn->service)
            && (pEnIt->instance == pEn->instance) && (pEnIt->idxOp1 == pEn->idxOp1) && (pEnIt->noOp1 == pEn->noOp1)) {
            return TRUE;
        }
    }
    return FALSE;
}
