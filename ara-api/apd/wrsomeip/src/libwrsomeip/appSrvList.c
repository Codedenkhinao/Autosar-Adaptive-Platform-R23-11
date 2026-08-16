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
This module is used to save references to the application services.
*/

/* includes */

#include <stdio.h>
#include <stdlib.h> /* for dynamic memory management */
#include <string.h> /* for memory copy functions*/
#include <arpa/inet.h>
#include <wrsomeip/appSrvList.h>
#include <wrsomeip/tcpServerEndpoint.h>
#include <wrsomeip/udpServerEndpoint.h>

/* defines */

/* private methods declaration */

static APP_CLNT_NODE* appClntListCreateNode(void* pClnt);
static APP_SRV_NODE* appSrvListCreateNode(void* pAppSrv);
static void appSrvListOffDeleteNode(APP_SRV_NODE* pServiceNd);
static void appSrvListRegDeleteNode(APP_SRV_NODE* pServiceNd);

/* public methods implementation */

/*******************************************************************************
 *
 * appSrvListNew - allocate new app services list
 *
 * This routine allocates and initializes a new app services list
 *
 * RETURNS: pointer to the new list
 */

APP_SRV_LIST* appSrvListNew(void)
{

    return (APP_SRV_LIST*)calloc(1, sizeof(APP_SRV_LIST));
}

/*******************************************************************************
 *
 * appSrvClntListNew - allocate new app client list
 *
 * This routine allocates and initializes a new app client list
 *
 * RETURNS: pointer to the new list
 */

APP_CLNT_LIST* appSrvClntListNew(void)
{
    return (APP_CLNT_LIST*)calloc(1, sizeof(APP_CLNT_LIST));
}

/*******************************************************************************
 *
 * appSrvListDestroy - delete an application services list
 *
 * This routine deletes the nodes of a services list
 *
 * RETURNS: N/A
 */

void appSrvListDestroy(APP_SRV_LIST* pAppSrvList)
{
    APP_SRV_NODE* pTmp = NULL;

    if (NULL != pAppSrvList) {
        while (NULL != pAppSrvList->headOff) /* offered list */
        {
            pTmp = pAppSrvList->headOff;
            pAppSrvList->headOff = pTmp->next;
            appSrvListOffDeleteNode(pTmp);
        }

        while (NULL != pAppSrvList->headReg) /* requested services list */
        {
            pTmp = pAppSrvList->headReg;
            pAppSrvList->headReg = pTmp->next;
            appSrvListRegDeleteNode(pTmp);
        }
    }
    free(pAppSrvList);
}

/*******************************************************************************
 *
 * appSrvListOffInsertClient - insert a new client node in the service
 *
 * This routine inserts a new client in the list of the specified offered service
 * at the end of list.
 *
 * RETURNS: N/A
 */

void appSrvListOffInsertClient(APP_SRV_OFF* pAppSrv, /* pointer to the service where the new node shall */
    /* be inserted */
    APP_CLNT* pClnt /* pointer to the new client */
)
{
    APP_CLNT_NODE* pTmpNode = NULL;
    APP_CLNT_LIST* pList = NULL;

    if ((pAppSrv == NULL) || (pAppSrv->pClntList == NULL)) {
        return;
    }

    pList = ((APP_CLNT_LIST*)pAppSrv->pClntList);
    pTmpNode = appClntListCreateNode(pClnt);
    if (pTmpNode == NULL) {
        return;
    }

    if (NULL == pList->head) {
        /* the list is empty */

        pList->head = pTmpNode;
        pList->tail = pTmpNode;
    } else {
        /* insert at the end */

        pList->tail->next = pTmpNode;
    }

    pList->len++;
}

/*******************************************************************************
 *
 * appSrvListOffSortInsert - insert a new node in a sorted list.
 *
 * This routine inserts a new offered service in to the sorted list
 *
 * RETURNS: N/A
 */

void appSrvListOffSortInsert(APP_SRV_LIST* pList, /* pointer to the list where the new node shall */
    /* be inserted*/
    APP_SRV_OFF* pAppSrv /* pointer to the new service */
)
{
    APP_SRV_NODE* pTmpNode;
    APP_SRV_NODE* pIt = NULL;

    if (pAppSrv == NULL) {
        return;
    }

    if (NULL == pList->headOff) {
        /* the list is empty */
        pTmpNode = appSrvListCreateNode(pAppSrv);
        if (pTmpNode != NULL) {
            pList->headOff = pTmpNode;
        }
    } else if (((APP_SRV_OFF*)pList->headOff->appSrv)->pSe->service > pAppSrv->pSe->service) {
        /* replace the head of the list */
        pTmpNode = appSrvListCreateNode(pAppSrv);
        if (pTmpNode != NULL) {
            pTmpNode->next = pList->headOff;
            pList->headOff = pTmpNode;
        }
    } else if ((1 == pList->lenOff)
        && (((APP_SRV_OFF*)pList->headOff->appSrv)->pSe->service <= pAppSrv->pSe->service)) {
        /* insert right after head when size is 1 */
        pTmpNode = appSrvListCreateNode(pAppSrv);
        if (pTmpNode != NULL) {
            pList->headOff->next = pTmpNode;
        }
    } else {
        /* insert somewhere in the list */

        pIt = pList->headOff;
        while (NULL != pIt->next) {
            if (((APP_SRV_OFF*)pIt->next->appSrv)->pSe->service > pAppSrv->pSe->service) {
                pTmpNode = appSrvListCreateNode(pAppSrv);
                if (pTmpNode != NULL) {
                    pTmpNode->next = pIt->next;
                    pIt->next = pTmpNode;
                }
                break;
            }
            pIt = pIt->next;
        }
    }
    pList->lenOff++;
}

/*******************************************************************************
 *
 * appSrvListRegSortInsert - insert a new node in a sorted list.
 *
 * This routine inserts a new requested service in to the sorted list
 *
 * RETURNS: N/A
 */

void appSrvListRegSortInsert(APP_SRV_LIST* pList, /* pointer to the list where the new node shall */
    /* be inserted */
    APP_SRV_REG* pAppSrv /* pointer to the new service*/
)
{
    APP_SRV_NODE* pIt = NULL;

    if (NULL == pList->headReg) {
        /* the list is empty */
        APP_SRV_NODE* pTmpNode = appSrvListCreateNode(pAppSrv);
        if (NULL != pTmpNode) {
            pList->headReg = pTmpNode;
        }
    } else if (((APP_SRV_REG*)pList->headReg->appSrv)->pSe->service > pAppSrv->pSe->service) {
        /* replace the head of the list */
        APP_SRV_NODE* pTmpNode = appSrvListCreateNode(pAppSrv);
        if (NULL != pTmpNode) {
            pTmpNode->next = pList->headReg;
            pList->headReg = pTmpNode;
        }
    } else if ((1 == pList->lenReg)
        && (((APP_SRV_REG*)pList->headReg->appSrv)->pSe->service <= pAppSrv->pSe->service)) {
        /* insert right after head when size is 1 */
        APP_SRV_NODE* pTmpNode = appSrvListCreateNode(pAppSrv);
        if (NULL != pTmpNode) {
            pList->headReg->next = pTmpNode;
        }
    } else {
        /* insert somewhere in the list */

        pIt = pList->headReg;
        while (NULL != pIt->next) {
            if (((APP_SRV_REG*)pIt->next->appSrv)->pSe->service > pAppSrv->pSe->service) {
                APP_SRV_NODE* pTmpNode = appSrvListCreateNode(pAppSrv);
                if (NULL != pTmpNode) {
                    pTmpNode->next = pIt->next;
                    pIt->next = pTmpNode;
                }
                break;
            }
            pIt = pIt->next;
        }
    }
    pList->lenReg++;
}

/*******************************************************************************
 *
 * appSrvListOffDeleteService - delete a service entry from the list
 *
 * This routine checks if the service to be deleted is part of the list and if so
 * it will remove the corresponding node.
 *
 * RETURNS: STATUS
 *  - (ERROR) - service to be deleted is not part of the list
 *  - (OK) - operation succeeded
 */

STATUS appSrvListOffDeleteService(APP_SRV_LIST* pList, /* pointer to the list from where the new entry */
    /* shall be removed*/
    APP_SRV_OFF* pAppSrv /* pointer to the service that shall be deleted */
)
{
    APP_SRV_NODE* pAppSrvNode;
    APP_SRV_NODE* pIt;
    APP_SRV_NODE* pTmp = NULL;
    STATUS rVal = ERROR;

    if (pAppSrv == NULL) {
        return rVal;
    }

    pAppSrvNode = appSrvListOffFindServiceInstance(pList, pAppSrv->pSe);
    if (pAppSrvNode != NULL) {
        if (pAppSrvNode == pList->headOff) {
            /* the head of the list shall be removed */

            pTmp = pList->headOff;
            pList->headOff = pTmp->next;
            appSrvListOffDeleteNode(pTmp);
        } else {
            pIt = pList->headOff;
            while (NULL != pIt) {
                APP_SRV_NODE* pPrev = NULL;
                pPrev = pIt;
                pIt = pIt->next;
                if ((((APP_SRV_OFF*)pIt->appSrv)->pSe->service == pAppSrv->pSe->service)
                    && (((APP_SRV_OFF*)pIt->appSrv)->pSe->instance == pAppSrv->pSe->instance)) {
                    /* current node shall be removed */

                    pPrev->next = pIt->next;
                    appSrvListOffDeleteNode(pIt);
                    break;
                }
            }
        }
        pList->lenOff--;
        rVal = OK;
    }

    return rVal;
}

/*******************************************************************************
 *
 * appSrvListRegDeleteService - delete a service entry from the list
 *
 * This routine checks if the service to be deleted is part of the list and if so
 * it will remove the corresponding node (requested services list).
 *
 * RETURNS: STATUS
 *  - (ERROR) - service to be deleted is not part of the list
 *  - (OK) - operation succeeded
 */

STATUS appSrvListRegDeleteService(APP_SRV_LIST* pList, /* pointer to the list from where the new entry */
    /* shall be removed */
    APP_SRV_OFF* pAppSrv /* pointer to the service that shall be deleted */
)
{
    APP_SRV_NODE* pIt = NULL;
    APP_SRV_NODE* pTmp = NULL;
    STATUS rVal;

    if (NULL != appSrvListRegFindServiceInstance(pList, pAppSrv->pSe)) {
        if ((((APP_SRV_REG*)pList->headReg->appSrv)->pSe->service == pAppSrv->pSe->service)
            && (((APP_SRV_REG*)pList->headReg->appSrv)->pSe->instance == pAppSrv->pSe->instance)) {
            /* the head of the list shall be removed */

            pTmp = pList->headReg;
            pList->headReg = pTmp->next;
            appSrvListRegDeleteNode(pTmp);
        } else {
            pIt = pList->headReg;
            while (NULL != pIt) {
                APP_SRV_NODE* pPrev = NULL;
                pPrev = pIt;
                pIt = pIt->next;
                if ((((APP_SRV_REG*)pIt->appSrv)->pSe->service == pAppSrv->pSe->service)
                    && (((APP_SRV_REG*)pIt->appSrv)->pSe->instance == pAppSrv->pSe->instance)) {
                    /* current node shall be removed */

                    pPrev->next = pIt->next;
                    appSrvListRegDeleteNode(pIt);
                    break;
                }
            }
        }
        pList->lenReg--;
        rVal = OK;
    } else {
        rVal = ERROR;
    }
    return rVal;
}

/*******************************************************************************
 *
 * appSrvListOffFindServiceInstance - search for a specific service instance
 *
 * This routine searches for a service instance in the offered services list.
 *
 * RETURNS: pointer to the service node if respective service is in the list or
 * NULL
 */

APP_SRV_NODE* appSrvListOffFindServiceInstance(APP_SRV_LIST* pList, SERV_ENTRY* pSe)
{
    APP_SRV_NODE* pIt = pList->headOff;

    while (NULL != pIt) {
        if ((((APP_SRV_OFF*)pIt->appSrv)->pSe->service == pSe->service)
            && (((APP_SRV_OFF*)pIt->appSrv)->pSe->instance == pSe->instance)) {
            break;
        } else {
            pIt = pIt->next;
        }
    }
    return pIt;
}

/*******************************************************************************
 *
 * appSrvListOffFindClient - search for a specific client
 *
 * This routine searches for a client in the specified offered service.
 *
 * RETURNS: pointer to the client node if respective client is in the list or
 * NULL
 */

APP_CLNT_NODE* appSrvListOffFindClient(APP_SRV_OFF* pAppSrv, struct sockaddr_in* pCAddr)
{
    APP_CLNT_NODE* pNode = NULL;

    pNode = ((APP_CLNT_LIST*)pAppSrv->pClntList)->head;
    while (NULL != pNode) {
        if ((pNode->clnt->cAddr.sin_addr.s_addr == pCAddr->sin_addr.s_addr)
            && (pNode->clnt->cAddr.sin_port == pCAddr->sin_port)) {
            break;
        } else {
            pNode = pNode->next;
        }
    }
    return pNode;
}

/*******************************************************************************
 *
 * appSrvListRegFindServiceInstance - search for a specific service instance
 *
 * This routine searches for a service instance in the requested services list.
 *
 * RETURNS: pointer to the service node if respective service is in the list or
 * NULL
 */

APP_SRV_NODE* appSrvListRegFindServiceInstance(APP_SRV_LIST* pList, SERV_ENTRY* pSe)
{
    APP_SRV_NODE* pIt = pList->headReg;

    while (NULL != pIt) {
        if ((((APP_SRV_OFF*)pIt->appSrv)->pSe->service == pSe->service)
            && (((APP_SRV_OFF*)pIt->appSrv)->pSe->instance == pSe->instance)) {
            break;
        } else {
            pIt = pIt->next;
        }
    }
    return pIt;
}

/*******************************************************************************
 *
 * appSrvListOffFindAllServiceInstances - search for all service instances in the
 * list
 *
 * This routine will search for all service instances in the list
 *
 * RETURNS: service list with all the instances of a specific service
 */

APP_SRV_LIST* appSrvListOffFindAllServiceInstances(APP_SRV_LIST* pList, APP_SRV_OFF* pAppSrv)
{
    APP_SRV_LIST* pServList;
    APP_SRV_NODE* pIt = pList->headOff;

    pServList = appSrvListNew();
    if (pServList == NULL) {
        return pServList;
    }

    while (NULL != pIt) {
        if (((APP_SRV_OFF*)pIt->appSrv)->pSe->service == pAppSrv->pSe->service) {
            appSrvListOffSortInsert(pServList, pIt->appSrv);
        }
        pIt = pIt->next;
    }

    if (0 == appSrvListOffGetSize(pServList)) {
        appSrvListDestroy(pServList);
        return NULL;
    } else {
        return pServList;
    }
}

/*******************************************************************************
 *
 * appSrvListGetSize - return the number of elements from the list
 *
 * This routine is returning the number of elements from the list (offered
 * services).
 *
 * RETURNS: number of nodes from the list
 */

int appSrvListOffGetSize(APP_SRV_LIST* pList)
{
    int len = 0;

    if (pList != NULL) {
        len = pList->lenOff;
    }

    return len;
}

/*******************************************************************************
 *
 * appSrvListRegGetSize - return the number of elements from the list
 *
 * This routine is returning the number of elements from the list (requested
 * services).
 *
 * RETURNS: number of nodes from the list
 */

int appSrvListRegGetSize(APP_SRV_LIST* pList)
{
    int len = 0;

    if (pList != NULL) {
        len = pList->lenReg;
    }

    return len;
}

#ifdef SOMEIP_SERV_LIST_DEBUG

/*******************************************************************************
 *
 * appSrvListPrint - print all the elements from the list
 *
 * This routine will print at the console all the available information
 * from the list's nodes
 *
 * RETURNS: N/A
 */

void appSrvListPrint(APP_SRV_LIST* pList)
{
    APP_SRV_NODE* pIt;
    APP_CLNT_NODE* pClntNode = NULL;
    char* pAddr = NULL;
    char* pLoc[SRV_LOC_MAX] = {"N/A", "LOC", "REM"};
    char* pProto = NULL;
    uint16_t port;
    APP_SRV_OFF* pAppSrvOff = NULL;
    APP_SRV_REG* pAppSrvReg = NULL;
    char address[INET6_ADDRSTRLEN];
    struct in6_addr addr_v6;

    printf("\nApplication services:");
    printf("\n\n1. Offered services:");

    if (NULL == pList->headOff) {
        printf("\nThe list is empty!\n");
    } else {
        pIt = pList->headOff;
        memset(address, 0, sizeof(address));
        printf("\n--------------------------------------------------");
        printf("\n[Serv  ][Inst  ][Loc][Addr           ][Port ][U/T]");
        while (NULL != pIt) {
            pAppSrvOff = (APP_SRV_OFF*)pIt->appSrv;
            if (pAppSrvOff->proto == SD_L4PROTO_TCP) {
                if (pAppSrvOff->pTcpSrvEp->lAddr.family == AF_INET) {
                    struct in_addr addr_v4;
                    addr_v4 = (*((struct sockaddr_in*)&pAppSrvOff->pTcpSrvEp->lAddr.addr)).sin_addr;
                    inet_ntop(AF_INET, &addr_v4.s_addr, address, sizeof(address));
                } else if (pAppSrvOff->pTcpSrvEp->lAddr.family == AF_INET6) {
                    struct in6_addr addr_v6;
                    addr_v6 = (*((struct sockaddr_in6*)&pAppSrvOff->pTcpSrvEp->lAddr.addr)).sin6_addr;
                    inet_ntop(AF_INET6, &addr_v6.s6_addr, address, sizeof(address));
                }
                port = pAppSrvOff->pTcpSrvEp->lPort;
                pProto = "TCP";
            } else {
                if (pAppSrvOff->pUdpSrvEp->lAddr.family == AF_INET) {
                    struct in_addr addr_v4;
                    addr_v4 = (*(struct sockaddr_in*)&pAppSrvOff->pUdpSrvEp->lAddr.addr).sin_addr;
                    inet_ntop(AF_INET, &addr_v4.s_addr, address, sizeof(address));
                } else if (pAppSrvOff->pUdpSrvEp->lAddr.family == AF_INET6) {
                    addr_v6 = (*(struct sockaddr_in6*)&pAppSrvOff->pUdpSrvEp->lAddr.addr).sin6_addr;
                    inet_ntop(AF_INET6, &addr_v6.s6_addr, address, sizeof(address));
                }
                port = pAppSrvOff->pUdpSrvEp->lPort;
                pProto = "UDP";
            }
            pAddr = address;

            printf("\n[0x%04X][0x%04X][%3s][%s][%5d][%3s]",
                pAppSrvOff->pSe->service,
                pAppSrvOff->pSe->instance,
                pLoc[pAppSrvOff->loc],
                pAddr,
                port,
                pProto);

            /* print registered clients */

            pClntNode = ((APP_CLNT_LIST*)pAppSrvOff->pClntList)->head;
            while (NULL != pClntNode) {
                APP_CLNT* pClnt = NULL;
                pClnt = pClntNode->clnt;
                printf("\n                [%3s][%15s][%5d]",
                    pLoc[SRV_LOC_REMOTE],
                    inet_ntoa(pClnt->cAddr.sin_addr),
                    ntohs(pClnt->cAddr.sin_port));
                pClntNode = pClntNode->next;
            }

            pIt = pIt->next;
        }
        printf("\n--------------------------------------------------");
    }

    printf("\n\n2. Registered services:");

    if (NULL == pList->headReg) {
        printf("\nThe list is empty!\n");
    } else {
        pIt = pList->headReg;
        memset(address, 0, sizeof(address));

        printf("\n--------------------------------------------------");
        printf("\n[Serv  ][Inst  ][Loc][Addr           ][Port ][U/T]");

        while (NULL != pIt) {
            pAppSrvReg = (APP_SRV_REG*)pIt->appSrv;
            if (pAppSrvReg->proto == SD_L4PROTO_TCP) {
                if (pAppSrvOff->pTcpSrvEp->lAddr.family == AF_INET) {
                    struct in_addr addr_v4;
                    addr_v4 = (*((struct sockaddr_in*)&pAppSrvReg->pTcpClntEp->lAddr.addr)).sin_addr;
                    inet_ntop(AF_INET, &addr_v4.s_addr, address, sizeof(address));
                } else if (pAppSrvOff->pTcpSrvEp->lAddr.family == AF_INET6) {
                    struct in6_addr addr_v6;
                    addr_v6 = (*((struct sockaddr_in6*)&pAppSrvReg->pTcpClntEp->lAddr.addr)).sin6_addr;
                    inet_ntop(AF_INET6, &addr_v6.s6_addr, address, sizeof(address));
                }
                pAddr = address;
                port = pAppSrvReg->pTcpClntEp->sPort;
                pProto = "TCP";
            } else if (pAppSrvReg->proto == SD_L4PROTO_UDP) {
                if (pAppSrvOff->pUdpSrvEp->lAddr.family == AF_INET) {
                    struct in_addr addr_v4;
                    addr_v4 = (*((struct sockaddr_in*)&pAppSrvReg->pUdpClntEp->lAddr.addr)).sin_addr;
                    inet_ntop(AF_INET, &addr_v4.s_addr, address, sizeof(address));
                } else if (pAppSrvOff->pUdpSrvEp->lAddr.family == AF_INET6) {
                    struct in6_addr addr_v6;
                    addr_v6 = (*((struct sockaddr_in6*)&pAppSrvReg->pUdpClntEp->lAddr.addr)).sin6_addr;
                    inet_ntop(AF_INET6, &addr_v6.s6_addr, address, sizeof(address));
                }
                pAddr = address;
                port = pAppSrvReg->pUdpClntEp->lPort;
                pProto = "UDP";
            } else /* unknown */
            {
                pAddr = "N/A";
                pProto = "N/A";
                port = 0;
            }

            printf("\n[0x%04X][0x%04X][%3s][%15s][%5d][%3s]",
                pAppSrvReg->pSe->service,
                pAppSrvReg->pSe->instance,
                pLoc[pAppSrvReg->loc],
                pAddr,
                port,
                pProto);
            pIt = pIt->next;
        }
        printf("\n--------------------------------------------------");
    }
}
#endif /* SOMEIP_SERV_LIST_DEBUG */

/*******************************************************************************
 *
 * appClntListCreateNode - allocate memory for a list node
 *
 * This routine allocates and initializes a new client list node
 *
 * RETURNS: pointer to the new node
 */

static APP_CLNT_NODE* appClntListCreateNode(void* pClnt)
{
    APP_CLNT_NODE* pClntNode;

    pClntNode = calloc(1, sizeof(APP_CLNT_NODE));
    if (pClntNode != NULL) {
        pClntNode->clnt = pClnt;
    }

    return pClntNode;
}

/*******************************************************************************
 *
 * appSrvListCreateNode - allocate memory for a list node
 *
 * This routine allocates and initializes a new service list node
 *
 * RETURNS: pointer to the new node
 */

static APP_SRV_NODE* appSrvListCreateNode(void* pAppSrv)
{
    APP_SRV_NODE* pSrvNode;

    pSrvNode = calloc(1, sizeof(APP_SRV_NODE));
    if (pSrvNode != NULL) {
        pSrvNode->appSrv = pAppSrv;
    }

    return pSrvNode;
}

/*******************************************************************************
 *
 * appSrvListDeleteNode - release the memory allocated for a list node
 *
 * This routine frees the memory allocated for a list node
 *
 * RETURNS: N/A
 */

static void appSrvListOffDeleteNode(APP_SRV_NODE* pSrvNode)
{
    free(pSrvNode);
}

/*******************************************************************************
 *
 * appSrvListRegDeleteNode - release the memory allocated for a list node
 *
 * This routine frees the memory allocated for a list node
 *
 * RETURNS: N/A
 */

static void appSrvListRegDeleteNode(APP_SRV_NODE* pSrvNode)
{
    free(pSrvNode);
}
