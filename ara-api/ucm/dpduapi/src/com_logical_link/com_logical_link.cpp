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

#include <functional>

#include "com_logical_link.h"
#include "com_primitive/com_primitive.h"
#include "logging/logging.h"

ComLogicalLink::ComLogicalLink(std::shared_ptr<ComParamBuffer>& initialBuffer,
    std::shared_ptr<URIDTable>& initialTable,
    std::unique_ptr<ComLinkProcessor> linkProcessor,
    void* pCllTag)
    : workingBuffer_{std::move(initialBuffer)}
    , uridTable_{std::move(initialTable)}
    , linkProcessor_{std::move(linkProcessor)}
    , pCllTag_{pCllTag}
{
    linkProcessor_->registerEventHandler([this](auto item) { eventHandler(std::move(item)); });
}

T_PDU_ERROR ComLogicalLink::connect()
{
    if (state_ == CllState::kOnline) {
        return PDU_ERR_CLL_CONNECTED;
    }
    auto ret = linkProcessor_->connect(*workingBuffer_, *uridTable_);
    if (ret == PDU_STATUS_NOERROR) {
        state_ = CllState::kOnline;
    }
    return ret;
}

T_PDU_ERROR ComLogicalLink::disconnect()
{
    if (state_ == CllState::kOffline) {
        return PDU_ERR_CLL_NOT_CONNECTED;
    }
    auto ret = linkProcessor_->disconnect();
    if (ret == PDU_STATUS_NOERROR) {
        state_ = CllState::kOffline;
        cllAppNotifierTask_.shutdown();
    }
    return ret;
}

T_PDU_ERROR ComLogicalLink::registerEventCallback(CllAppNotifierTask::CllAppHandlerType fnCB)
{
    cllAppNotifierTask_.registerCallback(std::move(fnCB), pCllTag_);
    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR
ComLogicalLink::getComParam(UNUM32 uiParamId, std::shared_ptr<PDU_PARAM_ITEM>& param) const
{
    auto paramPtr = workingBuffer_->getComParam(uiParamId);
    if (paramPtr) {
        param = std::move(paramPtr);
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_INVALID_PARAMETERS;
}

T_PDU_ERROR ComLogicalLink::setComParam(const PDU_PARAM_ITEM& param)
{
    if (state_ == CllState::kOnline) {
        // not able to set com parameter while cll is online
        return PDU_ERR_FCT_FAILED;
    }
    if (workingBuffer_->setComParam(param)) {
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_INVALID_PARAMETERS;
}

T_PDU_ERROR ComLogicalLink::getURIDTable(std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM>& table) const
{
    auto itemPtr = uridTable_->getTableItem();
    if (itemPtr) {
        table = std::move(itemPtr);
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_FCT_FAILED;
}

T_PDU_ERROR
ComLogicalLink::setURIDTable(const PDU_UNIQUE_RESP_ID_TABLE_ITEM& table)
{
    if (state_ == CllState::kOnline) {
        // not able to set unique id com parameters while cll is online
        return PDU_ERR_FCT_FAILED;
    }
    if (uridTable_->set(table)) {
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_FCT_FAILED;
}

T_PDU_ERROR ComLogicalLink::startComPrimitive(T_PDU_COPT uiCoPType,
    UNUM32 uiCoPDataSize,
    UNUM8* pCoPData,
    const PDU_COP_CTRL_DATA* pCopCtrlData,
    void* pCoPTag,
    UNUM32* hCoP)
{
    if (hCoP == nullptr) {
        return PDU_ERR_INVALID_PARAMETERS;
    }
    auto cop = ComPrimitive::create(uiCoPType, uiCoPDataSize, pCoPData, pCopCtrlData, pCoPTag);
    *hCoP = cop->getHandle();
    return linkProcessor_->send(std::move(cop));
}

T_PDU_ERROR
ComLogicalLink::getEventItem(std::shared_ptr<PDU_EVENT_ITEM>& item)
{
    if (evtQueue_.try_pop(item)) {
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_EVENT_QUEUE_EMPTY;
}

void ComLogicalLink::eventHandler(std::shared_ptr<PDU_EVENT_ITEM> eventItem)
{
    PduApiLogger::LogInfo() << "ComLogicalLink::eventHandler type: "
                            << std::to_string(static_cast<UNUM32>(eventItem->ItemType));
    if (eventItem->ItemType == PDU_IT_RESULT) {
        auto resultdata = reinterpret_cast<PDU_RESULT_DATA*>(eventItem->pData);
        PduApiLogger::LogInfo() << "ComLogicalLink::eventHandler Result Event got "
                                << std::to_string(resultdata->NumDataBytes) << " bytes";
    }

    if (evtQueue_.empty_and_push(std::move(eventItem))) {
        // notify application via callback if Event Queue was empty before adding an
        // event
        cllAppNotifierTask_.notify();
    }
}
