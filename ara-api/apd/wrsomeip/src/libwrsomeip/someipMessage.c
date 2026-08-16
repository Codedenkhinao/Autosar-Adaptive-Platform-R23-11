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

#include <stdlib.h> /* for dynamic memory management */
#include <wrsomeip/someipMessage.h>
#include <wrsomeip/someipLogger.h>
#include <string.h>

LOCAL SOMEIP_PAYLOAD* someipMsgTpSave(SOMEIP_MESSAGE_TP* pMsgTp, SOMEIP_MESSAGE* pMsgTx);

/****************************************************************************
 *
 * someipHeaderNew - create new SOME/IP message header
 *
 * This routine allocates new SOME/IP message header.
 *
 * RETURNS:
 * - pointer to the new create message header
 * - NULL - memory allocation fails
 *
 * SEE ALSO: someipHeaderDelete()
 */

SOMEIP_HEADER* someipHeaderNew(void)
{
    return (SOMEIP_HEADER*)calloc(1, sizeof(SOMEIP_HEADER));
}

/****************************************************************************
 *
 * someipHeaderDelete - delete SOME/IP message header
 *
 * This routine frees the existing SOME/IP message header.
 *
 * RETURNS: N/A
 *
 * SEE ALSO: someipHeaderNew()
 */

void someipHeaderDelete(SOMEIP_HEADER* pHeader)
{
    free(pHeader);
}

/****************************************************************************
 *
 * someipMessageNew - create new SOME/IP message
 *
 * This routine allocates new SOME/IP message.
 *
 * RETURNS:
 * - pointer to the new create message
 * - NULL - memory allocation fails
 *
 * SEE ALSO: someipMessageDelete()
 */

SOMEIP_MESSAGE* someipMessageNew(void)
{
    return (SOMEIP_MESSAGE*)calloc(1, sizeof(SOMEIP_MESSAGE));
}

/****************************************************************************
 *
 * someipMessageDelete - delete SOME/IP message
 *
 * This routine frees the existing SOME/IP message.
 *
 * RETURNS: N/A
 *
 * SEE ALSO: someipMessageNew()
 */

void someipMessageDelete(SOMEIP_MESSAGE* pMsg, BOOL is_rcv_msg)
{
    if (pMsg != NULL) {
        someipSerialDelete(pMsg->pSer);
        someipHeaderDelete(pMsg->pHdr);

        /* local format is used for network messages passed to application */

        if (pMsg->pLData != NULL) {
            free(pMsg->pLData);
        }

        /*
         * if msg is received, pData will be released on termination of rcv
         * thread otherwise it's freed here
         */

        if (!is_rcv_msg && pMsg->pData != NULL) {
            free(pMsg->pData);
        }
        free(pMsg);
    }
}

/****************************************************************************
 *
 * someipMessageInit - initialize SOME/IP message
 *
 * This routine initialize the header and serializer of the message.
 *
 * RETURNS:
 * - OK if initialization succeeds
 * - ERROR in case when part of the initialization fails
 *
 * SEE ALSO: someipMessageNew()
 */

STATUS someipMessageInit(SOMEIP_MESSAGE* pMsg)
{
    SOMEIP_SERIAL* pSer;
    SOMEIP_HEADER* pHdr;

    pSer = someipSerialNew(pMsg->pData, pMsg->sz);
    if (pSer != NULL) {
        pHdr = someipHeaderNew();
        if (pHdr != NULL) {
            pMsg->pSer = pSer;
            pHdr->pItsMsg = (void*)pMsg;
            pMsg->pHdr = pHdr;

            /* PRS_SOMEIPSD_00161 */

            pHdr->protVer = SOMEIP_PROTOCOL_VERSION;

            /* PRS_SOMEIPSD_00162 */

            pHdr->ifaceVer = SOMEIP_INTERFACE_VERSION;

            return OK;
        }
        free(pSer);
    }

    return ERROR;
}

/******************************************************************************
 *
 * someipMessageHeaderSerial - serialize header of the message
 *
 * This routine is used to serialize the header fields into the message output
 * buffer
 *
 * RETURNS: TRUE if serialization succeeds, FALSE if it fails
 */

BOOL someipMessageHeaderSerial(SOMEIP_MESSAGE* pMsg)
{
    BOOL rc = TRUE;
    SOMEIP_HEADER* pHdr;
    SOMEIP_SERIAL* pSer;

    pHdr = pMsg->pHdr;
    pSer = pMsg->pSer;

    rc &= pSer->pSer16(pSer, &pHdr->service, 1);
    rc &= pSer->pSer16(pSer, &pHdr->method, 1);
    rc &= pSer->pSer32(pSer, &pHdr->length, 1, FALSE);
    rc &= pSer->pSer16(pSer, &pHdr->client, 1);
    rc &= pSer->pSer16(pSer, &pHdr->session, 1);
    rc &= pSer->pSer8(pSer, &pHdr->protVer, 1); /* PRS_SOMEIP_00052 */
    rc &= pSer->pSer8(pSer, &pHdr->ifaceVer, 1); /* PRS_SOMEIP_00053 */
    rc &= pSer->pSer8(pSer, &pHdr->msgType, 1); /* PRS_SOMEIP_00055 */
    rc &= pSer->pSer8(pSer, &pHdr->retCode, 1); /* PRS_SOMEIP_00058 */

    return rc;
}

/******************************************************************************
 *
 * someipMessageHeaderDeserial - deserialize header of the message
 *
 * This routine is used to deserialize the header fields from the the message
 * input buffer
 *
 * RETURNS: TRUE if deserialization succeeds,
 *          FALSE if it fails
 */

BOOL someipMessageHeaderDeserial(SOMEIP_MESSAGE* pMsg)
{
    BOOL rc = TRUE;
    SOMEIP_HEADER* pHdr;
    SOMEIP_SERIAL* pSer;

    pHdr = pMsg->pHdr;
    pSer = pMsg->pSer;

    rc &= pSer->pDes16(pSer, &pHdr->service, 1);
    rc &= pSer->pDes16(pSer, &pHdr->method, 1);
    rc &= pSer->pDes32(pSer, &pHdr->length, 1, FALSE);
    rc &= pSer->pDes16(pSer, &pHdr->client, 1);
    rc &= pSer->pDes16(pSer, &pHdr->session, 1);
    rc &= pSer->pDes8(pSer, &pHdr->protVer, 1); /* PRS_SOMEIP_00052 */
    rc &= pSer->pDes8(pSer, &pHdr->ifaceVer, 1); /* PRS_SOMEIP_00053 */
    rc &= pSer->pDes8(pSer, &pHdr->msgType, 1); /* PRS_SOMEIP_00055 */
    rc &= pSer->pDes8(pSer, &pHdr->retCode, 1); /* PRS_SOMEIP_00058 */

    return rc;
}

/******************************************************************************
 *
 * someipCreateSendMsg - create message for sending purpose
 *
 * This routine is used to create generic message for sending purpose (request/
 * response).
 *
 * RETURNS: create message if successfully create and initialized, NULL if
 * can not create message or can not be initialized.
 */

LOCAL SOMEIP_MESSAGE* someipCreateSendMsg(BOOL reliable)
{
    SOMEIP_MESSAGE* pMsg;

    pMsg = someipMessageNew();
    if (pMsg == NULL) {
        return NULL;
    }
    pMsg->sz = SOMEIP_SD_MAX_TCP_PAYLOAD;
    pMsg->pData = malloc(pMsg->sz);
    if (pMsg->pData == NULL) {
        someipMessageDelete(pMsg, NOT_RCV_MSG);
        return NULL;
    }
    if (someipMessageInit(pMsg) != OK) {
        someipMessageDelete(pMsg, NOT_RCV_MSG);
        return NULL;
    }
    pMsg->reliable = reliable;
    pMsg->pHdr->protVer = SOMEIP_PROTOCOL_VERSION;
    pMsg->pHdr->ifaceVer = SOMEIP_INTERFACE_VERSION;
    pMsg->pHdr->length = SOMEIP_HEADER_SIZE;

    return pMsg;
}

/******************************************************************************
 *
 * someipCreateRequest - create SOME/IP request message
 *
 * This routine is used to create request message. Default parameters are set.
 *
 * RETURNS: created message if success, NULL if can not create message.
 */

SOMEIP_MESSAGE* someipCreateRequest(BOOL reliable)
{
    SOMEIP_MESSAGE* pMsgReq;

    pMsgReq = someipCreateSendMsg(reliable);
    if (pMsgReq == NULL) {
        return NULL;
    }
    pMsgReq->pHdr->msgType = E_REQUEST;
    pMsgReq->pHdr->retCode = E_OK;

    return pMsgReq;
}

/******************************************************************************
 *
 * someipCreateResponse - create SOME/IP response message
 *
 * This routine is used to create response message based on the supplied request
 * message. Default parameters are set using request parameters.
 *
 * RETURNS: created message if success, NULL if can not create message.
 */

SOMEIP_MESSAGE* someipCreateResponse(SOMEIP_MESSAGE* pMsgReq)
{
    SOMEIP_MESSAGE* pMsgResp;

    pMsgResp = someipCreateSendMsg(pMsgReq->reliable);
    if (pMsgResp == NULL) {
        return NULL;
    }
    pMsgResp->pHdr->msgType = E_RESPONSE;
    pMsgResp->pHdr->retCode = E_OK;

    pMsgResp->pHdr->service = pMsgReq->pHdr->service;
    pMsgResp->pHdr->instance = pMsgReq->pHdr->instance;
    pMsgResp->pHdr->method = pMsgReq->pHdr->method;
    pMsgResp->pHdr->client = pMsgReq->pHdr->client;
    pMsgResp->pHdr->session = pMsgReq->pHdr->session;
    pMsgResp->pHdr->protVer = pMsgReq->pHdr->protVer;
    pMsgResp->pHdr->ifaceVer = pMsgReq->pHdr->ifaceVer;
    pMsgResp->isLoc = pMsgReq->isLoc;

    return pMsgResp;
}

/******************************************************************************
 *
 * someipCreateNotifMsg - create SOME/IP notification message
 *
 * This routine is used to create notification message. Default parameters are
 * set and reliable.
 *
 * RETURNS: created message if success, NULL if can not create message.
 */

SOMEIP_MESSAGE* someipCreateNotifMsg(BOOL reliable)
{
    SOMEIP_MESSAGE* pMsg;

    pMsg = someipCreateSendMsg(reliable);
    if (pMsg == NULL) {
        return NULL;
    }
    pMsg->pHdr->msgType = E_NOTIFICATION;
    pMsg->pHdr->retCode = E_OK;

    return pMsg;
}

/******************************************************************************
 *
 * someipCreateRecvMsg - create message for receive path
 *
 * This routine is used to create a message that will be used for receiving path.
 *
 * RETURNS: SOMEIP message if create, NULL if any error occurs.
 */

SOMEIP_MESSAGE* someipCreateRecvMsg(uint8_t* pData, uint32_t len)
{
    SOMEIP_MESSAGE* pMsg;

    pMsg = someipMessageNew();
    if (pMsg == NULL) {
        return NULL;
    }
    pMsg->sz = len;
    pMsg->pData = pData;
    if (someipMessageInit(pMsg) != OK) {
        someipMessageDelete(pMsg, RCV_MSG);
        return NULL;
    }
    return pMsg;
}

/****************************************************************************
 *
 * someipMsgTpNew - create new SOME/IP TP message
 *
 * This routine allocates new SOME/IP TP message.
 *
 * RETURNS:
 * - pointer to the new create TP message
 * - NULL - memory allocation fails
 *
 * SEE ALSO: someipMessageTpDelete()
 */

SOMEIP_MESSAGE_TP* someipMsgTpNew(void)
{
    return (SOMEIP_MESSAGE_TP*)calloc(1, sizeof(SOMEIP_MESSAGE_TP));
}

/****************************************************************************
 *
 * someipMsgTpDelete - delete SOME/IP TP message
 *
 * This routine frees the existing SOME/IP TP message.
 *
 * RETURNS: N/A
 *
 * SEE ALSO: someipMessageTpNew()
 */

void someipMsgTpDelete(SOMEIP_MESSAGE_TP* pMsgTp)
{
    if (pMsgTp == NULL) {
        return;
    }
    someipPayloadDelete(pMsgTp->pPld);
    free(pMsgTp);
}

/****************************************************************************
 *
 * someipMsgTpSave - make a copy of the payload to be sent over SOME/IP TP
 *
 * This routine makes a copy of the message payload to be sent in segments on TP
 * message.
 *
 * RETURNS: pointer
 */

LOCAL SOMEIP_PAYLOAD* someipMsgTpSave(SOMEIP_MESSAGE_TP* pMsgTp, SOMEIP_MESSAGE* pMsgTx)
{
    uint8_t* pData;
    SOMEIP_PAYLOAD* pPld;

    pMsgTp->pldSize = pMsgTx->pPld->size;
    pData = malloc(pMsgTx->pPld->size);
    if (pData == NULL) {
        return NULL;
    }

    memcpy(pData, pMsgTx->pPld->pData, pMsgTx->pPld->size);
    pPld = someipPayloadNew(pData, pMsgTp->pldSize);
    if (pPld == NULL) {
        free(pData);
        return NULL;
    }
    pMsgTp->pPld = pPld;

    return pPld;
}

/******************************************************************************
 *
 * someipMsgTpTxCreate - create TP message
 *
 * This routine is used to create a TP message that will be used for sending
 * path.
 *
 * RETURNS: SOMEIP TP message if create, NULL if any error occurs.
 */

SOMEIP_MESSAGE_TP* someipMsgTpTxCreate(SOMEIP_MESSAGE* pMsgTx)
{
    SOMEIP_MESSAGE_TP* pMsgTp;

    pMsgTp = someipMsgTpNew();
    if (pMsgTp == NULL) {
        return NULL;
    }

    /* make a copy of the original message */

    if (someipMsgTpSave(pMsgTp, pMsgTx) == NULL) {
        someipMsgTpDelete(pMsgTp);
        return NULL;
    }

    /* create segment message to be sent */

    pMsgTp->pMsgSeg = someipCreateSendMsg(pMsgTx->reliable);
    if (pMsgTp->pMsgSeg == NULL) {
        someipMsgTpDelete(pMsgTp);
        return NULL;
    }
    (void)memcpy(pMsgTp->pMsgSeg->pHdr, pMsgTx->pHdr, sizeof(SOMEIP_HEADER));
    pMsgTp->pMsgSeg->pHdr->msgType = (MESSAGE_TYPE)(SOMEIP_TP_MESSAGE_TYPE | pMsgTp->pMsgSeg->pHdr->msgType);

    pMsgTp->pTmr = NULL;

    return pMsgTp;
}

/******************************************************************************
 *
 * someipMsgTpTxStart - start TP sending timer
 *
 * This routine is used to start TP sending timer.
 *
 * RETURNS: OK if timer started, return error if not successful.
 */

STATUS someipMsgTpTxStart(SOMEIP_MESSAGE_TP* pMsgTp, SOMEIP_TIMER_CONNECT_FUNC handler)
{
    int rc;

    if (pMsgTp == NULL) {
        return ERROR;
    }

    pMsgTp->pTmr = timerCreate();
    if (pMsgTp->pTmr == NULL) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-TP - Failed to create send timer");
        return ERROR;
    }

    timerConnect(pMsgTp->pTmr, handler, (void*)pMsgTp);

    rc = someipMsgTpTxNext(pMsgTp, pMsgTp->initDel);
    if (rc != OK) {
        timerDelete(pMsgTp->pTmr);
        pMsgTp->pTmr = NULL;
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-TP - Failled to start send timer");
        return rc;
    }

    pMsgTp->pos = 0;
    pMsgTp->segCnt = 0;
    pMsgTp->curSeg = 0;

    return OK;
}

/******************************************************************************
 *
 * someipMsgTpTxNext - restart TP sending timer
 *
 * This routine is used to restart TP sending timer.
 *
 * RETURNS: OK if timer restarted, return error if not successful.
 */

STATUS someipMsgTpTxNext(SOMEIP_MESSAGE_TP* pMsgTp, uint32_t delay)
{
    int rc;

    rc = timerSetTime(pMsgTp->pTmr, delay);
    if (rc != OK) {
        SOMEIP_LOG(SOMEIP_LOG_ERROR, "SOME/IP-TP - Failled to start send timer");
        return rc;
    }
    return OK;
}

/******************************************************************************
 *
 * someipMsgTpTxStop - stop TP sending timer
 *
 * This routine is used to stop TP sending timer.
 *
 * RETURNS: N/A
 */

void someipMsgTpTxStop(SOMEIP_MESSAGE_TP* pMsgTp)
{
    (void)timerCancel(pMsgTp->pTmr);
}
