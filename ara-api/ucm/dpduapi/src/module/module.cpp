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

#include "module.h"
#include "mdf/mdf.h"
#include "ara/core/string.h"

std::uint32_t Module::getModuleTypeId()
{
    return moduleTypeId_;
}
ara::core::String Module::getModuleVendorName()
{
    return vendorModuleName_;
}
ara::core::String Module::getModuleAdditionalInfo()
{
    return vendorAdditionalInfo_;
}

T_PDU_ERROR Module::getEventItem(UNUM32 hCll, std::shared_ptr<PDU_EVENT_ITEM>& item)
{
    if (!clls_.count(hCll)) {
        return PDU_ERR_INVALID_HANDLE;
    }
    return clls_[hCll]->getEventItem(item);
}

T_PDU_ERROR Module::connect()
{
    moduleState_ = ModuleState::kReady;
    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR Module::disconnect()
{
    moduleState_ = ModuleState::kAvailable;
    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR Module::cllConnect(UNUM32 hCll)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->connect();
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::cllDisconnect(UNUM32 hCll)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->disconnect();
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::createComLogicalLink(PDU_RSC_DATA* /*pRscData*/,
    UNUM32 resourceId,
    void* pCllTag,
    UNUM32* phCll,
    PDU_FLAG_DATA* /*pCllCreateFlag*/)
{
    if (moduleState_ == ModuleState::kReady) {
        static std::uint32_t hCll = 0;
        mdf::ComParamTable tables = mdf::readInitialComParams(moduleTypeId_, resourceId);
        auto cll_proc = mdf::getComLinkProcessor(moduleTypeId_, resourceId);
        if (cll_proc && phCll) {
            auto cll
                = std::make_unique<ComLogicalLink>(tables.comParams, tables.uridParams, std::move(cll_proc), pCllTag);
            *phCll = hCll;
            clls_.insert(std::make_pair<UNUM32, std::unique_ptr<ComLogicalLink>>(hCll++, std::move(cll)));

            return PDU_STATUS_NOERROR;
        }
        return PDU_ERR_INVALID_PARAMETERS;
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::destroyComLogicalLink(UNUM32 hCll)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        clls_.erase(iter);
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::registerEventCallback(UNUM32 hMod, UNUM32 hCll, CALLBACKFNC fnCB)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        auto callback = [hMod, fnCB, hCll](auto a, auto b) { fnCB(a, hMod, hCll, b, nullptr); };
        return iter->second->registerEventCallback(callback);
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::startComPrimitive(UNUM32 hCll,
    T_PDU_COPT uiCoPType,
    UNUM32 uiCoPDataSize,
    UNUM8* pCoPData,
    PDU_COP_CTRL_DATA* pCopCtrlData,
    void* pCoPTag,
    UNUM32* phCoP)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->startComPrimitive(uiCoPType, uiCoPDataSize, pCoPData, pCopCtrlData, pCoPTag, phCoP);
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR
Module::getURIDTable(UNUM32 hCll, std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM>& table)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->getURIDTable(table);
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR
Module::setURIDTable(UNUM32 hCll, const PDU_UNIQUE_RESP_ID_TABLE_ITEM& pUniqueRespIdTable)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->setURIDTable(pUniqueRespIdTable);
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::getComParam(UNUM32 hCll, UNUM32 uiParamId, std::shared_ptr<PDU_PARAM_ITEM>& paramItem)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->getComParam(uiParamId, paramItem);
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

T_PDU_ERROR Module::setComParam(UNUM32 hCll, const PDU_PARAM_ITEM& pParamItem)
{
    if (moduleState_ == ModuleState::kReady) {
        auto iter = clls_.find(hCll);
        if (iter == clls_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second->setComParam(pParamItem);
    }
    return PDU_ERR_MODULE_NOT_CONNECTED;
}

E_PDU_STATUS Module::getPduStatus() const
{
    switch (moduleState_) {
    case ModuleState::kReady:
        return PDU_MODST_READY;
    case ModuleState::kAvailable:
        return PDU_MODST_AVAIL;
    default:
        PduApiLogger::LogError() << "Module has unknown state";
        throw std::logic_error("Unknown state for module");
    }
}
