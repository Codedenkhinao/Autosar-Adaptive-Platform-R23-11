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

#include <algorithm>

#include "com_params/urid_table_impl.h"
#include "logging/logging.h"

namespace
{

void DeleteParamData(PDU_PARAM_ITEM* paramItem)
{
    if (paramItem->pComParamData) {
        switch (paramItem->ComParamDataType) {
        case PDU_PT_UNUM32: {
            UNUM32* data = reinterpret_cast<UNUM32*>(paramItem->pComParamData);
            PduApiLogger::LogInfo() << "Deleting param item UNUM32 data";
            delete data;
        } break;
        default:;
        }
    }
}

void DeleteUniqueRespData(PDU_ECU_UNIQUE_RESP_DATA* respData)
{
    if (respData->NumParamItems) {
        for (UNUM32 i{0}; i < respData->NumParamItems; ++i) {
            DeleteParamData(respData->pParams + i);
        }
        delete[] respData->pParams;
    }
}

void DeleteUniqueRespIdTable(PDU_UNIQUE_RESP_ID_TABLE_ITEM* table)
{
    if (table->NumEntries) {
        for (UNUM32 i{0}; i < table->NumEntries; ++i) {
            DeleteUniqueRespData(table->pUniqueData + i);
        }
        delete[] table->pUniqueData;
    }
    delete table;
}

std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM> createUniqueRespIdTableItem(
    const ara::core::Vector<URIDTableEntryImpl>& entries)
{
    auto itemPtr = new PDU_UNIQUE_RESP_ID_TABLE_ITEM{PDU_IT_UNIQUE_RESP_ID_TABLE, 0, nullptr};
    std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM> smartItemPtr(itemPtr, DeleteUniqueRespIdTable);

    smartItemPtr->NumEntries = entries.size();
    smartItemPtr->pUniqueData = new PDU_ECU_UNIQUE_RESP_DATA[smartItemPtr->NumEntries];
    for (UNUM32 i{0}; i < smartItemPtr->NumEntries; ++i) {
        smartItemPtr->pUniqueData[i].UniqueRespIdentifier = entries[i].uniqueRespIdentifier();
        smartItemPtr->pUniqueData[i].NumParamItems = entries[i].size();
        smartItemPtr->pUniqueData[i].pParams = new PDU_PARAM_ITEM[smartItemPtr->pUniqueData[i].NumParamItems];

        auto iter = entries[i].cbegin();
        for (UNUM32 itemCnt{0}; itemCnt < smartItemPtr->pUniqueData[i].NumParamItems; ++itemCnt) {
            smartItemPtr->pUniqueData[i].pParams[itemCnt].ItemType = PDU_IT_PARAM;
            smartItemPtr->pUniqueData[i].pParams[itemCnt].ComParamId = iter->first.id;
            smartItemPtr->pUniqueData[i].pParams[itemCnt].ComParamDataType = iter->second.paramType;
            smartItemPtr->pUniqueData[i].pParams[itemCnt].ComParamClass = iter->second.paramClass;
            smartItemPtr->pUniqueData[i].pParams[itemCnt].pComParamData = nullptr;
            switch (iter->second.paramType) {
            case PDU_PT_UNUM32:
                smartItemPtr->pUniqueData[i].pParams[itemCnt].pComParamData
                    = new UNUM32(std::get<UNUM32>(iter->second.data));
                break;
            default:
                PduApiLogger::LogError() << "Com Param Data Type is not supported";
            }
            ++iter;
        }
    }
    return smartItemPtr;
}

}  // namespace

bool URIDTableImpl::empty() const
{
    return entries_.empty();
}

const URIDTableEntry& URIDTableImpl::operator[](std::size_t pos) const
{
    return entries_[pos];
}

std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM> URIDTableImpl::getTableItem() const
{
    return createUniqueRespIdTableItem(entries_);
}

bool URIDTableImpl::set(const PDU_UNIQUE_RESP_ID_TABLE_ITEM& tableItem)
{
    ara::core::Vector<URIDTableEntryImpl> newEntries;

    for (UNUM32 i{0}; i < tableItem.NumEntries; ++i) {
        URIDTableEntryImpl entry{tableItem.pUniqueData[i].UniqueRespIdentifier};
        PduApiLogger::LogInfo() << "Adding new entry to URIDTable";
        if (entries_[0].size() != tableItem.pUniqueData[i].NumParamItems) {
            PduApiLogger::LogError() << "Wrong number of com parameters provided";
            return false;
        }
        for (UNUM32 paramCnt{0}; paramCnt < tableItem.pUniqueData[i].NumParamItems; ++paramCnt) {
            auto paramId = tableItem.pUniqueData[i].pParams[paramCnt].ComParamId;

            auto paramName = entries_[0].getComParamNameById(paramId);
            if (paramName.empty()) {
                PduApiLogger::LogError() << "Adding a com parameter not supported by protocol";
                return false;
            }
            entry.addComParam(paramId,
                paramName,
                tableItem.pUniqueData[i].pParams[paramCnt].ComParamDataType,
                tableItem.pUniqueData[i].pParams[paramCnt].ComParamClass,
                tableItem.pUniqueData[i].pParams[paramCnt].pComParamData);
        }
        newEntries.push_back(std::move(entry));
    }
    entries_ = std::move(newEntries);
    return true;
}

URIDTableImpl::URIDTableImpl(URIDTableEntryImpl&& entry)
    : URIDTable()
{
    entries_.push_back(std::move(entry));
}
