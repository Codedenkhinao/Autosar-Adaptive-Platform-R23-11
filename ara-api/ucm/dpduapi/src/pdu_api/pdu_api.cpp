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

#include "ara/core/vector.h"
#include <cstring>

#include "pdu_api.h"
#include "logging/logging.h"
#include "mdf/mdf.h"
#include "com_primitive/cop_event.h"

PduApi::PduApi()
{ }

T_PDU_ERROR PduApi::PDUConstruct(CHAR8* /*OptionStr*/, void* /*_pAPITag*/)
{
    T_PDU_ERROR pduResult = PDU_ERR_FCT_FAILED;
    PduApiLogger::LogInfo() << "PDUConstruct called";

    if (PduApiState::kUnconstructed == pduapiStatus_) {
        // Detect all available modules
        ara::core::Vector<Module> detectedModules = mdf::detectMVCImodules();
        std::uint32_t hmod = 0;
        for (auto& module : detectedModules) {
            availableModules_.insert(std::pair<UNUM32, Module>(hmod++, std::move(module)));
        }
        // Return No-error status
        pduResult = PDU_STATUS_NOERROR;
        pduapiStatus_ = PduApiState::kConstructed;
    } else {
        pduResult = PDU_ERR_SHARING_VIOLATION;
    }

    return pduResult;
}

T_PDU_ERROR PduApi::PDUDestruct()
{
    availableModules_.clear();
    pduData_.clear();
    pduapiStatus_ = PduApiState::kUnconstructed;
    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR PduApi::PDUModuleConnect(UNUM32 hMod)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.connect();
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUModuleDisconnect(UNUM32 hMod)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.disconnect();
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

std::shared_ptr<PDU_MODULE_ITEM> PduApi::createModuleItem()
{
    auto ModuleItemDeleter = [](auto ptr) {
        PduApiLogger::LogInfo() << "PduApi: Deleting module item";
        if (ptr->pModuleData) {
            delete[] ptr->pModuleData->pVendorModuleName;
            delete[] ptr->pModuleData->pVendorAdditionalInfo;
            delete[] ptr->pModuleData;
        }
        delete ptr;
    };

    PDU_MODULE_DATA* moduleDataList = nullptr;
    if (availableModules_.size() > 0) {
        moduleDataList = new PDU_MODULE_DATA[availableModules_.size()];
    }

    std::uint32_t iter = 0;
    for (auto& module : availableModules_) {
        PDU_MODULE_DATA moduleData{module.second.getModuleTypeId(),
            module.first,
            new char[module.second.getModuleVendorName().size() + 1],
            new char[module.second.getModuleAdditionalInfo().size() + 1],
            module.second.getPduStatus()};
        std::strcpy(moduleData.pVendorModuleName, module.second.getModuleVendorName().c_str());
        std::strcpy(moduleData.pVendorAdditionalInfo, module.second.getModuleAdditionalInfo().c_str());

        moduleDataList[iter] = moduleData;
        iter++;
    }

    auto itemPtr = new PDU_MODULE_ITEM{PDU_IT_MODULE_ID, static_cast<UNUM32>(availableModules_.size()), moduleDataList};
    return std::shared_ptr<PDU_MODULE_ITEM>(itemPtr, ModuleItemDeleter);
}

T_PDU_ERROR PduApi::PDUGetModuleIds(PDU_MODULE_ITEM** pModuleIdList)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pModuleIdList) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto item = createModuleItem();
        *pModuleIdList = item.get();
        pduData_.emplace_back(std::move(item));

        return PDU_STATUS_NOERROR;
    }

    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUDestroyItem(PDU_ITEM* pItem)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pItem) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto it = std::find_if(pduData_.begin(), pduData_.end(), [pItem](const auto& v) {
            bool found{false};
            std::visit(
                [pItem, &found](const auto& obj) { found = (reinterpret_cast<PDU_ITEM*>(obj.get()) == pItem); }, v);
            return found;
        });

        if (it == pduData_.end()) {
            return PDU_ERR_INVALID_PARAMETERS;
        } else {
            pduData_.erase(it);
            return PDU_STATUS_NOERROR;
        }
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUCreateComLogicalLink(UNUM32 hMod,
    PDU_RSC_DATA* pRscData,
    UNUM32 resourceId,
    void* pCllTag,
    UNUM32* phCll,
    PDU_FLAG_DATA* pCllCreateFlag)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.createComLogicalLink(pRscData, resourceId, pCllTag, phCll, pCllCreateFlag);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUDestroyComLogicalLink(UNUM32 hMod, UNUM32 hCll)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.destroyComLogicalLink(hCll);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUConnect(UNUM32 hMod, UNUM32 hCll)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.cllConnect(hCll);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUDisconnect(UNUM32 hMod, UNUM32 hCll)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.cllDisconnect(hCll);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDURegisterEventCallback(UNUM32 hMod, UNUM32 hCll, CALLBACKFNC fnCB)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.registerEventCallback(hMod, hCll, fnCB);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUGetEventItem(UNUM32 hMod, UNUM32 hCll, PDU_EVENT_ITEM** pEventItem)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pEventItem) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }

        std::shared_ptr<PDU_EVENT_ITEM> item;
        E_PDU_ERROR ret = iter->second.getEventItem(hCll, item);

        if (ret != PDU_STATUS_NOERROR) {
            return ret;
        }

        *pEventItem = item.get();
        pduData_.emplace_back(std::move(item));

        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUStartComPrimitive(UNUM32 hMod,
    UNUM32 hCll,
    T_PDU_COPT uiCoPType,
    UNUM32 uiCoPDataSize,
    UNUM8* pCoPData,
    PDU_COP_CTRL_DATA* pCopCtrlData,
    void* pCoPTag,
    UNUM32* phCoP)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.startComPrimitive(hCll, uiCoPType, uiCoPDataSize, pCoPData, pCopCtrlData, pCoPTag, phCoP);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUGetComParam(UNUM32 hMod, UNUM32 hCll, UNUM32 uiParamId, PDU_PARAM_ITEM** pParamItem)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pParamItem) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        std::shared_ptr<PDU_PARAM_ITEM> item;
        E_PDU_ERROR ret = iter->second.getComParam(hCll, uiParamId, item);

        if (ret != PDU_STATUS_NOERROR) {
            return ret;
        }

        *pParamItem = item.get();
        pduData_.emplace_back(std::move(item));
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUSetComParam(UNUM32 hMod, UNUM32 hCll, PDU_PARAM_ITEM* pParamItem)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pParamItem) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.setComParam(hCll, *pParamItem);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUGetUniqueRespIdTable(UNUM32 hMod,
    UNUM32 hCll,
    PDU_UNIQUE_RESP_ID_TABLE_ITEM** pUniqueRespIdTable)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pUniqueRespIdTable) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM> item;
        E_PDU_ERROR ret = iter->second.getURIDTable(hCll, item);

        if (ret != PDU_STATUS_NOERROR) {
            return ret;
        }

        *pUniqueRespIdTable = item.get();
        pduData_.emplace_back(std::move(item));
        return PDU_STATUS_NOERROR;
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}

T_PDU_ERROR PduApi::PDUSetUniqueRespIdTable(UNUM32 hMod, UNUM32 hCll, PDU_UNIQUE_RESP_ID_TABLE_ITEM* pUniqueRespIdTable)
{
    if (PduApiState::kConstructed == pduapiStatus_) {
        if (!pUniqueRespIdTable) {
            return PDU_ERR_INVALID_PARAMETERS;
        }
        auto iter = availableModules_.find(hMod);
        if (iter == availableModules_.end()) {
            return PDU_ERR_INVALID_HANDLE;
        }
        return iter->second.setURIDTable(hCll, *pUniqueRespIdTable);
    }
    return PDU_ERR_PDUAPI_NOT_CONSTRUCTED;
}
