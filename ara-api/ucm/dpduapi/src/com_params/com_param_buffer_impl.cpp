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

#include <iostream>

#include "com_param_buffer_impl.h"
#include "logging/logging.h"

bool ComParamBufferImpl::setComParam(const PDU_PARAM_ITEM& param)
{
    ParamKey key{param.ComParamId, ""};
    auto paramIt = params_.find(key);
    if (paramIt == params_.end())
        return false;
    switch (paramIt->second.paramType) {
    case PDU_PT_UNUM32: {
        const UNUM32 value = *(reinterpret_cast<const UNUM32*>(param.pComParamData));
        paramIt->second.data = value;
    } break;
    default:
        PduApiLogger::LogError() << "Com Param Data Type is not supported";
        return false;
    }
    return true;
}

namespace
{

std::shared_ptr<PDU_PARAM_ITEM> CreatePduParamItem(UNUM32 id, T_PDU_PT paramType, T_PDU_PC paramClass, const void* data)
{
    auto PduParamItemDeleter = [](auto ptr) {
        if (ptr->pComParamData) {
            switch (ptr->ComParamDataType) {
            case PDU_PT_UNUM32: {
                UNUM32* comParamData = reinterpret_cast<UNUM32*>(ptr->pComParamData);
                PduApiLogger::LogInfo() << "Deleting param item UNUM32 data";
                delete comParamData;
            } break;
            default:
                PduApiLogger::LogError() << "Com Param Data Type is not supported";
            }
        }
        PduApiLogger::LogInfo() << "Deleting param item id: " << std::to_string(ptr->ComParamId);
        delete ptr;
    };
    auto itemPtr = new PDU_PARAM_ITEM{PDU_IT_PARAM, id, paramType, paramClass, nullptr};
    std::shared_ptr<PDU_PARAM_ITEM> smartItemPtr(itemPtr, PduParamItemDeleter);

    switch (paramType) {
    case PDU_PT_UNUM32: {
        const UNUM32 value = *(reinterpret_cast<const UNUM32*>(data));
        smartItemPtr->pComParamData = new UNUM32(value);
    } break;
    default:
        PduApiLogger::LogError() << "Com Param Data Type is not supported";
        return nullptr;
    }

    return smartItemPtr;
}

}  // namespace

std::shared_ptr<PDU_PARAM_ITEM> ComParamBufferImpl::getComParam(UNUM32 paramId) const
{
    ParamKey key{paramId, ""};
    auto iter = params_.find(key);
    if (iter != params_.end()) {
        const void* pData;
        std::visit([&pData](auto& v) { pData = &v; }, iter->second.data);
        return CreatePduParamItem(paramId, iter->second.paramType, iter->second.paramClass, pData);
    }
    return nullptr;
}

ara::core::String ComParamBufferImpl::getComParamNameById(UNUM32 paramId) const
{
    ParamKey key{paramId, ""};
    auto iter = params_.find(key);
    if (iter != params_.end()) {
        return iter->first.name;
    }
    return ara::core::String();
}

ComParamData ComParamBufferImpl::getComParamByName(ara::core::StringView name) const
{
    ParamKey key{0, ara::core::String(name)};
    auto iter = params_.find(key);
    if (iter != params_.end()) {
        return iter->second.data;
    }
    return ComParamData{};
}

bool ComParamBufferImpl::addComParam(UNUM32 id,
    const ara::core::String& name,
    T_PDU_PT paramType,
    T_PDU_PC paramClass,
    const void* data)
{
    ParamKey key{id, name};
    if (params_.find(key) != params_.end())
        return false;
    ComParamData prmData;

    switch (paramType) {
    case PDU_PT_UNUM32: {
        const UNUM32 value = *(reinterpret_cast<const UNUM32*>(data));
        prmData = value;
    } break;
    default:
        return false;
    }
    params_.insert({key, {paramType, paramClass, prmData}});
    return true;
}

std::size_t ComParamBufferImpl::size() const
{
    return params_.size();
}
