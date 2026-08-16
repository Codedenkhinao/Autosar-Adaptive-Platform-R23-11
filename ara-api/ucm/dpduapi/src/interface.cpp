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

#include "pdu_api/pdu_api.h"

EXTERNC T_PDU_ERROR PDUConstruct(CHAR8* OptionStr, void* pAPITag)
{
    return PduApi::getInstance()->PDUConstruct(OptionStr, pAPITag);
}

EXTERNC T_PDU_ERROR PDUDestruct()
{
    return PduApi::getInstance()->PDUDestruct();
}

EXTERNC T_PDU_ERROR PDUModuleConnect(UNUM32 hMod)
{
    return PduApi::getInstance()->PDUModuleConnect(hMod);
}

EXTERNC T_PDU_ERROR PDUModuleDisconnect(UNUM32 hMod)
{
    return PduApi::getInstance()->PDUModuleDisconnect(hMod);
}

EXTERNC T_PDU_ERROR PDUGetModuleIds(PDU_MODULE_ITEM** pModuleIdList)
{
    return PduApi::getInstance()->PDUGetModuleIds(pModuleIdList);
}

EXTERNC T_PDU_ERROR PDUGetVersion(UNUM32 /*hMod*/, PDU_VERSION_DATA* /*pVersionData*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUGetResourceIds(UNUM32 /*hMod*/,
    PDU_RSC_DATA* /*pResourceIdData*/,
    PDU_RSC_ID_ITEM** /*pResourceIdList*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUDestroyItem(PDU_ITEM* pItem)
{
    return PduApi::getInstance()->PDUDestroyItem(pItem);
}

EXTERNC T_PDU_ERROR PDUGetResourceStatus(PDU_RSC_STATUS_ITEM* /*pResourceStatus*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUCreateComLogicalLink(UNUM32 hMod,
    PDU_RSC_DATA* pRscData,
    UNUM32 uiResourceId,
    void* pCllTag,
    UNUM32* phCll,
    PDU_FLAG_DATA* pCllCreateFlag)
{
    return PduApi::getInstance()->PDUCreateComLogicalLink(hMod, pRscData, uiResourceId, pCllTag, phCll, pCllCreateFlag);
}

EXTERNC T_PDU_ERROR PDUDestroyComLogicalLink(UNUM32 hMod, UNUM32 hCll)
{
    return PduApi::getInstance()->PDUDestroyComLogicalLink(hMod, hCll);
}

EXTERNC T_PDU_ERROR PDUConnect(UNUM32 hMod, UNUM32 hCll)
{
    return PduApi::getInstance()->PDUConnect(hMod, hCll);
}

EXTERNC T_PDU_ERROR PDUDisconnect(UNUM32 hMod, UNUM32 hCll)
{
    return PduApi::getInstance()->PDUDisconnect(hMod, hCll);
}

EXTERNC T_PDU_ERROR PDURegisterEventCallback(UNUM32 hMod, UNUM32 hCll, CALLBACKFNC fnCB)
{
    return PduApi::getInstance()->PDURegisterEventCallback(hMod, hCll, fnCB);
}

EXTERNC T_PDU_ERROR PDUGetEventItem(UNUM32 hMod, UNUM32 hCll, PDU_EVENT_ITEM** pEventItem)
{
    return PduApi::getInstance()->PDUGetEventItem(hMod, hCll, pEventItem);
}

EXTERNC T_PDU_ERROR PDUStartComPrimitive(UNUM32 hMod,
    UNUM32 hCll,
    T_PDU_COPT uiCoPType,
    UNUM32 uiCoPDataSize,
    UNUM8* pCoPData,
    PDU_COP_CTRL_DATA* pCopCtrlData,
    void* pCoPTag,
    UNUM32* phCoP)
{
    return PduApi::getInstance()->PDUStartComPrimitive(
        hMod, hCll, uiCoPType, uiCoPDataSize, pCoPData, pCopCtrlData, pCoPTag, phCoP);
}

EXTERNC T_PDU_ERROR PDUGetComParam(UNUM32 hMod, UNUM32 hCll, UNUM32 uiParamId, PDU_PARAM_ITEM** pParamItem)
{
    return PduApi::getInstance()->PDUGetComParam(hMod, hCll, uiParamId, pParamItem);
}

EXTERNC T_PDU_ERROR PDUSetComParam(UNUM32 hMod, UNUM32 hCll, PDU_PARAM_ITEM* pParamItem)
{
    return PduApi::getInstance()->PDUSetComParam(hMod, hCll, pParamItem);
}

EXTERNC T_PDU_ERROR PDUGetLastError(UNUM32 /*hMod*/,
    UNUM32 /*hCll*/,
    T_PDU_ERR_EVT* /*pErrorCode*/,
    UNUM32* /*phCoP*/,
    UNUM32* /*pTimestamp*/,
    UNUM32* /*pExtraErrorInfo*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUGetUniqueRespIdTable(UNUM32 hMod,
    UNUM32 hCll,
    PDU_UNIQUE_RESP_ID_TABLE_ITEM** pUniqueRespIdTable)
{
    return PduApi::getInstance()->PDUGetUniqueRespIdTable(hMod, hCll, pUniqueRespIdTable);
}

EXTERNC T_PDU_ERROR PDUSetUniqueRespIdTable(UNUM32 hMod, UNUM32 hCll, PDU_UNIQUE_RESP_ID_TABLE_ITEM* pUniqueRespIdTable)
{
    return PduApi::getInstance()->PDUSetUniqueRespIdTable(hMod, hCll, pUniqueRespIdTable);
}

EXTERNC T_PDU_ERROR PDUIoCtl(UNUM32 /*hMod*/,
    UNUM32 /*hCll*/,
    UNUM32 /*uiIoCtlCommandId*/,
    PDU_DATA_ITEM* /*pInputData*/,
    PDU_DATA_ITEM** /*pOutputData*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUGetObjectId(UNUM32 /*uiPDUObjectType*/, CHAR8* /*pszShortName*/, UNUM32* /*pPDUObjectId*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUCancelComPrimitive(UNUM32 /*hMod*/, UNUM32 /*hCll*/, UNUM32 /*hCoP*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUGetTimestamp(UNUM32 /*hMod*/, UNUM32* /*puiTimestamp*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUGetStatus(UNUM32 /*hMod*/,
    UNUM32 /*hCll*/,
    UNUM32 /*hCoP*/,
    T_PDU_STATUS* /*puiStatusCode*/,
    UNUM32* /*puiTimestamp*/,
    UNUM32* /*puiExtraInfo*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUGetConflictingResources(UNUM32 /*uiResourceId*/,
    PDU_MODULE_ITEM* /*pModuleList*/,
    PDU_RSC_CONFLICT_ITEM** /*pConflictList*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDULockResource(UNUM32 /*hMod*/, UNUM32 /*hCll*/, UNUM32 /*uiLockMask*/)
{
    return PDU_ERR_FCT_FAILED;
}

EXTERNC T_PDU_ERROR PDUUnlockResource(UNUM32 /*hMod*/, UNUM32 /*hCll*/, UNUM32 /*uiLockMask*/)
{
    return PDU_ERR_FCT_FAILED;
}
