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
DESCRIPTION
This module is used to handle services list in SOME/IP.
It offers routine for: create and destroy lists, insert new, delete and find
nodes.
*/

/* includes */

#include <stdio.h>
#include <stdlib.h> /* for dynamic memory management */
#include <string.h> /* for memory copy functions*/
#include <wrsomeip/serviceList.h>
#include <wrsomeip/someipLogger.h>

/* forward declarations */

LOCAL serviceNode* serviceListCreateNode(SERV_ENTRY* pSe, CLIENT cclientId);
LOCAL void serviceListDeleteNode(serviceNode* pSn);

/******************************************************************************
 *
 * serviceListNew - allocate new services list
 *
 * This routine allocates and initializes a new services list
 *
 * RETURNS: pointer to the new list
 */

serviceList* serviceListNew(void)
{
    serviceList* pList = malloc(sizeof(serviceList));
    if (pList != NULL) {
        SLIST_INIT(pList);
    }
    return pList;
}

/******************************************************************************
 *
 * serviceListDestroy - delete a services list
 *
 * This routine deletes the nodes of a services list
 *
 * RETURNS: N/A
 */

void serviceListDestroy(serviceList* pSl)
{

    if (NULL != pSl) {
        while (!SLIST_EMPTY(pSl)) {
            serviceNode* pTmp;
            pTmp = SLIST_FIRST(pSl);
            SLIST_REMOVE_HEAD(pSl, node);

            /* clean option list for each service node */

            OPTION_NODE* pOpN;
            pOpN = SLIST_FIRST(&pTmp->sdOptLst);
            while (pOpN != NULL) {
                free(pOpN->pOption->pSpec);
                free(pOpN->pOption);
                OPTION_NODE* pOpNPrev;
                pOpNPrev = pOpN;
                pOpN = SLIST_NEXT(pOpN, node); /* handle next node */
                free(pOpNPrev); /* now free previous */
            }

            free(pTmp);
        }
        free(pSl);
    }
}

/******************************************************************************
 *
 * serviceListSortInsert - insert a new node in a sorted list. Note: List is not sorted
 *
 * This routine will insert a service in to the sorted list
 *
 * RETURNS: pointer to the new node if successfully created, NULL if error
 */

serviceNode* serviceListSortInsert(serviceList* pSl, SERV_ENTRY* pSe, CLIENT clientId, OPT_LST* pOptLst, BOOL isLocal)
{
    serviceNode* pTmpNode;

    pTmpNode = serviceListCreateNode(pSe, clientId);
    if (pTmpNode == NULL) {
        return NULL;
    }

    SLIST_INIT(&pTmpNode->sdOptLst);
    pTmpNode->isLocal = isLocal;

    if (pOptLst != NULL) {
        SLIST_FIRST(&pTmpNode->sdOptLst) = SLIST_FIRST(pOptLst);
    }

    SLIST_INSERT_HEAD(pSl, pTmpNode, node);

    return pTmpNode;
}

/******************************************************************************
 *
 * serviceListDeleteService - delete a service entry from the list
 *
 * This routine will check if the service to be deleted is part of
 * the list and if so will remove the corresponding node. There should be most
 * only 1 node matching the conditions.
 *
 *
 * RETURNS: STATUS
 *  - (ERROR) - service to be deleted is not part of the list
 *  - (OK) - operation succeeded
 */

STATUS serviceListDeleteService(serviceList* pSl, SERV_ENTRY* pSe)
{
    serviceNode* pTmp = NULL;
    STATUS rVal = ERROR;

    pTmp = serviceListFindServiceInstance(pSl, pSe, 0);
    if (NULL != pTmp) {
        SLIST_REMOVE(pSl, pTmp, _serviceNode, node);
        serviceListDeleteNode(pTmp);

        rVal = OK;
    }
    return rVal;
}

/******************************************************************************
 *
 * serviceListFindServiceInstance - search for a specific service instance
 * in the list
 *
 * This routine will search for a service instance in the list
 * For FIND entries it is allowed to have multiple instances of requesters for
 * same service id - instance id, but from different clients.
 *
 * RETURNS: pointer to the service node if respective service is in the list or
 * NULL
 */

serviceNode* serviceListFindServiceInstance(serviceList* pSl, SERV_ENTRY* pSe, CLIENT clnt)
{
    serviceNode* pIt = NULL;

    SLIST_FOREACH(pIt, pSl, node)
    {
        if ((pIt->s.service == pSe->service) && (pIt->s.instance == pSe->instance)
            && ((pIt->s.type == SD_EN_OFFER_SERV) || ((pIt->s.type == SD_EN_FIND_SERV) && (pIt->c == clnt)))) {
            break;
        }
    }

    return pIt;
}

/******************************************************************************
 *
 * serviceListGetLocalOfferServices - get the list of local offered services
 *
 * This routine will search for a service instance in the list matching with the
 * passed parameters:
 * - service id - should be specified
 * - instance id - should be specified or 0xFFFF (for all instances)
 * - major version - should be specified or 0xFF (for any major version)
 * - minor version - should be specified or 0xFFFFFFFF (for any minor version)
 *
 * RETURNS: service list with all the found matching instances
 */

serviceList* serviceListGetLocalOfferServices(serviceList* pSl,
    SD_SERVICE service,
    SD_INSTANCE instance,
    SD_MAJOR_VERSION majorV,
    SD_MINOR_VERSION minorV)
{
    serviceList* pSlNew;
    serviceNode* pIt = NULL;

    pSlNew = serviceListNew();

    if (NULL == pSlNew) {
        return NULL;
    }

    SLIST_FOREACH(pIt, pSl, node)
    {
        if (pIt->isLocal && (pIt->s.service == service)
            && ((pIt->s.instance == instance) || (instance == SOMEIP_ANY_INSTANCE))
            && ((pIt->s.majVer == majorV) || (majorV == SOMEIP_ANY_MAJOR))
            && ((pIt->s.minVer == minorV) || (minorV == SOMEIP_ANY_MINOR))) {
            OPT_LST* pOptLstCp;
            pOptLstCp = serviceListDuplicateOptionsList(&pIt->sdOptLst);
            serviceListSortInsert(pSlNew, &pIt->s, pIt->c, pOptLstCp, TRUE);
            free(pOptLstCp);
        }
    }

    if (SLIST_EMPTY(pSlNew)) {
        serviceListDestroy(pSlNew);
        pSlNew = NULL;
    }
    return pSlNew;
}

/******************************************************************************
 *
 * serviceListFindAllServiceInstances - search for a all service instances
 * in the list
 *
 * This routine will search for all service instances in the list
 *
 * RETURNS: service list with all the instances of a specific service
 */

serviceList* serviceListFindAllServiceInstances(serviceList* pSl, SERV_ENTRY* pSe)
{
    serviceList* pRetSl;
    serviceNode* pIt = NULL;

    pRetSl = serviceListNew();
    if (pRetSl == NULL) {
        return NULL;
    }
    SLIST_FOREACH(pIt, pSl, node)
    {
        if (pIt->s.service == pSe->service) {
            serviceListSortInsert(pRetSl, &pIt->s, pIt->c, NULL, TRUE);
        }
    }

    if (SLIST_EMPTY(pRetSl)) {
        serviceListDestroy(pRetSl);
        pRetSl = NULL;
    }
    return pRetSl;
}

#ifdef SOMEIP_SERV_LIST_DEBUG

/******************************************************************************
 *
 * serviceListPrintOp - print option details
 *
 * This routine will print option information details from the option node.
 *
 * RETURNS: N/A
 */

void serviceListPrintOp(OPTION_NODE* pOpN)
{
    OPTION* pOp;
    OP_IPV4_6* pOpIp;
    OP_CONFIG* pOpConf;
    char opInfo[PRINT_OPTION_INFO_LEN] = {0};
    char* pType;

    pOp = pOpN->pOption;

    switch (pOp->type) {
    case SD_OP_IP4_ENDPOINT:
        pType = "IPv4";
        break;
    case SD_OP_IP6_ENDPOINT:
        pType = "IPv6";
        break;
    case SD_OP_CONFIGURATION:
        pType = "Conf";
        break;
    default:
        pType = " N/A ";
        break;
    }

    /* IPv4/IPv6 endpoint */

    if ((pOp->type == SD_OP_IP4_ENDPOINT) || (pOp->type == SD_OP_IP4_MULTICAST) || (pOp->type == SD_OP_IP6_ENDPOINT)
        || (pOp->type == SD_OP_IP6_MULTICAST)) {
        char* pProto;
        void* pAddr;
        int family;
        pOpIp = pOp->pSpec;
        switch (pOpIp->proto) {
        case SD_L4PROTO_TCP:
            pProto = "TCP";
            break;
        case SD_L4PROTO_UDP:
            pProto = "UDP";
            break;
        default:
            pProto = "N/A";
            break;
        }

        switch (pOp->type) {
        case SD_OP_IP4_ENDPOINT:
        case SD_OP_IP4_MULTICAST:
            pAddr = &pOpIp->addr4_6.v4.s_addr;
            family = AF_INET;
            break;
        case SD_OP_IP6_ENDPOINT:
        case SD_OP_IP6_MULTICAST:
            pAddr = &pOpIp->addr4_6.v6.s6_addr;
            family = AF_INET6;
            break;
        default:
            pAddr = NULL;
            family = AF_UNSPEC;
            break;
        }

        char address[INET6_ADDRSTRLEN];
        if (NULL == inet_ntop(family, pAddr, address, sizeof(address))) {
            snprintf(opInfo, PRINT_OPTION_INFO_LEN, "no address:%d:%s", pOpIp->port, pProto);
        } else {
            snprintf(opInfo, PRINT_OPTION_INFO_LEN, "%s:%d:%s", address, pOpIp->port, pProto);
        }
    } else if (pOp->type == SD_OP_CONFIGURATION) {
        pOpConf = pOp->pSpec;
        snprintf(opInfo, PRINT_OPTION_INFO_LEN, "%s=%s", pOpConf->key, pOpConf->value);
    } else {
        snprintf(opInfo, PRINT_OPTION_INFO_LEN, "no option details");
    }

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "+  [%03d][%4s][%-35s]", pOp->length, pType, opInfo);
}

/******************************************************************************
 *
 * serviceListPrint - print all the elements from the list
 *
 * This routine will print all the available information from the list's nodes
 *
 * RETURNS: N/A
 */

void serviceListPrint(serviceList* pSl)
{
    serviceNode* pIt = NULL;
    OPTION_NODE* pOpNode = NULL;
    char* type;
    char buf[PRINT_OPTION_INFO_LEN];

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "Service list");

    if (SLIST_EMPTY(pSl)) {
        SOMEIP_LOG(SOMEIP_LOG_DEBUG, " empty!");
        return;
    }

    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "---------------------------------------------------");
    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "[TYPE][ SERV ][ INST ][ CLNT ][L][MAJ ][MIN       ]");
    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "+OP[LEN][TYPE][INFO                               ]");
    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "---------------------------------------------------");

    SLIST_FOREACH(pIt, pSl, node)
    {
        switch (pIt->s.type) {
        case SD_EN_FIND_SERV:
            type = "REQ";
            break;
        case SD_EN_OFFER_SERV:
            type = "OFF";
            break;
        default:
            type = "N/A";
            break;
        }

        snprintf(buf, PRINT_OPTION_INFO_LEN, "[0x%02X][0x%08X]", pIt->s.majVer, pIt->s.minVer);
        SOMEIP_LOG(SOMEIP_LOG_DEBUG,
            "[%-4s][0x%04X][0x%04X][0x%04X][%d]%s",
            type,
            pIt->s.service,
            pIt->s.instance,
            pIt->c,
            pIt->isLocal,
            buf);

        SLIST_FOREACH(pOpNode, &pIt->sdOptLst, node)
        {
            serviceListPrintOp(pOpNode);
        }
    }
    SOMEIP_LOG(SOMEIP_LOG_DEBUG, "---------------------------------------------------");

    return;
}

#endif

/******************************************************************************
 *
 * serviceListClientFind - find client in service list
 *
 * This routine is used to find client in the list.
 *
 * RETURNS: client if found, 0 otherwise.
 */

CLIENT serviceListClientFind(serviceList* pSl, SD_SERVICE service)
{
    CLIENT retVal = SOMEIP_CLIENT_INVALID;
    serviceNode* pIt = NULL;

    SLIST_FOREACH(pIt, pSl, node)
    {
        if (pIt->s.service == service) {
            retVal = pIt->c;
            break;
        }
    }

    return retVal;
}

/******************************************************************************
 *
 * serviceListCreateNode - allocate memory for a list node
 *
 * This routine allocates and initializes a new service list node
 *
 * RETURNS: pointer to the new node
 */

LOCAL serviceNode* serviceListCreateNode(SERV_ENTRY* pSe, CLIENT clnt)
{
    serviceNode* pSn;

    pSn = malloc(sizeof(serviceNode));
    if (pSn != NULL) {
        memset(pSn, 0, sizeof(serviceNode));
        memcpy(&pSn->s, pSe, sizeof(SERV_ENTRY));
        pSn->c = clnt;
        pSn->nrEventGroups = 0;
        SLIST_NEXT(pSn, node) = NULL;
    }

    return pSn;
}

/******************************************************************************
 *
 * serviceListDeleteNode - release the memory allocated for a list node
 *
 * This routine frees the memory allocated for a list node
 *
 * RETURNS: N/A
 */

LOCAL void serviceListDeleteNode(serviceNode* pSn)
{
    free(pSn);
}

/*******************************************************************************
 *
 * serviceListDuplicateOptionsList - duplicate options list
 *
 * This function is used to duplicate the Options List.
 *
 * RETURNS: options list for entry node
 */

OPT_LST* serviceListDuplicateOptionsList(OPT_LST* pOptLst)
{
    OPT_LST* pOptLstCpy;
    OPTION_NODE* pOpNode = NULL;
    size_t sz;

    pOptLstCpy = malloc(sizeof(OPT_LST));
    if (NULL == pOptLstCpy) {
        return NULL;
    }

    SLIST_INIT(pOptLstCpy);
    SLIST_FOREACH(pOpNode, pOptLst, node)
    {
        OPTION_NODE* pOpNodeNew;
        pOpNodeNew = (OPTION_NODE*)malloc(sizeof(OPTION_NODE));
        if (pOpNodeNew == NULL) {
            free(pOptLstCpy);
            return NULL;
        }

        SLIST_NEXT(pOpNodeNew, node) = NULL;
        pOpNodeNew->pOption = malloc(sizeof(OPTION));
        if (NULL == pOpNodeNew->pOption) {
            free(pOpNodeNew);
            free(pOptLstCpy);
            return NULL;
        }
        pOpNodeNew->pOption->length = pOpNode->pOption->length;
        pOpNodeNew->pOption->type = pOpNode->pOption->type;
        switch (pOpNodeNew->pOption->type) {
        case SD_OP_IP4_ENDPOINT:
        case SD_OP_IP6_ENDPOINT:
        case SD_OP_IP4_MULTICAST:
        case SD_OP_IP6_MULTICAST:
            sz = sizeof(OP_IPV4_6);
            break;
        case SD_OP_CONFIGURATION:
            sz = sizeof(OP_CONFIG);
            break;
        default:
            sz = 0;
            break;
        }

        if (sz != 0) {
            pOpNodeNew->pOption->pSpec = malloc(sz);
        } else {
            pOpNodeNew->pOption->pSpec = NULL;
        }

        if (pOpNodeNew->pOption->pSpec != NULL) {
            memcpy(pOpNodeNew->pOption->pSpec, pOpNode->pOption->pSpec, sz);
        }

        SLIST_INSERT_HEAD(pOptLstCpy, pOpNodeNew, node);
    }
    return pOptLstCpy;
}
