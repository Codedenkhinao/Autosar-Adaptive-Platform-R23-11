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

#include <cstring>

#include "cop_event.h"
#include "logging/logging.h"

namespace
{
/// @brief Custom deleter used to safely delete nested structs
auto PduEventItemDeleter = [](auto ptr) {
    if (ptr->pData) {
        switch (ptr->ItemType) {
        case PDU_IT_RESULT: {
            PduApiLogger::LogInfo() << "copEvent: Deleting event item result data";
            PDU_EXTRA_INFO* extraInfo
                = reinterpret_cast<PDU_EXTRA_INFO*>(reinterpret_cast<PDU_RESULT_DATA*>(ptr->pData)->pExtraInfo);
            delete extraInfo;

            UNUM8* dataBytes = reinterpret_cast<UNUM8*>(reinterpret_cast<PDU_RESULT_DATA*>(ptr->pData)->pDataBytes);
            delete[] dataBytes;

            PDU_RESULT_DATA* resultData = reinterpret_cast<PDU_RESULT_DATA*>(ptr->pData);
            delete resultData;
        } break;
        case PDU_IT_ERROR: {
            PDU_ERROR_DATA* errorData = reinterpret_cast<PDU_ERROR_DATA*>(ptr->pData);
            delete errorData;
        } break;
        case PDU_IT_STATUS: {
            T_PDU_STATUS* infoData = reinterpret_cast<T_PDU_STATUS*>(ptr->pData);
            delete infoData;
        } break;
        default:;
        }
    }
    PduApiLogger::LogInfo() << "copEvent: Deleting event item";
    delete ptr;
};

std::shared_ptr<PDU_EVENT_ITEM> createPDUEventItem(T_PDU_IT itemType, UNUM32 hCoP, void* pCoPTag, UNUM32 timestamp)
{
    auto itemPtr = new PDU_EVENT_ITEM{itemType, hCoP, pCoPTag, timestamp, nullptr};
    return std::shared_ptr<PDU_EVENT_ITEM>(itemPtr, PduEventItemDeleter);
}
}  // namespace

std::shared_ptr<PDU_EVENT_ITEM> copEvent::createCoPStatusEvent(std::shared_ptr<ComPrimitive> cp, T_PDU_STATUS copStatus)
{
    auto smartItemPtr = createPDUEventItem(PDU_IT_STATUS, cp->getHandle(), cp->getTag(), 1337);
    smartItemPtr->pData = new T_PDU_STATUS(copStatus);
    return smartItemPtr;
}

std::shared_ptr<PDU_EVENT_ITEM> copEvent::createCoPResultEvent(std::shared_ptr<ComPrimitive> cp,
    UNUM8* buffer,
    UNUM32 size)
{
    auto smartItemPtr = createPDUEventItem(PDU_IT_RESULT, cp->getHandle(), cp->getTag(), 1337);

    PduApiLogger::LogInfo() << "copEvent: Reserving " << std::to_string(size) << " bytes";

    auto extraInfo = new PDU_EXTRA_INFO{0, 0, nullptr, nullptr};
    auto resultData = new PDU_RESULT_DATA{{0, nullptr}, 0, 0, {0, nullptr}, 0, 0, extraInfo, size, nullptr};
    resultData->pDataBytes = new UNUM8[size];
    std::memcpy(resultData->pDataBytes, buffer, size);
    resultData->NumDataBytes = size;
    smartItemPtr->pData = resultData;

    return smartItemPtr;
}

std::shared_ptr<PDU_EVENT_ITEM> copEvent::createCoPErrorEvent(std::shared_ptr<ComPrimitive> cp, T_PDU_ERR_EVT copError)
{
    auto smartItemPtr = createPDUEventItem(PDU_IT_ERROR, cp->getHandle(), cp->getTag(), 1337);
    smartItemPtr->pData = new PDU_ERROR_DATA{copError, 0};
    return smartItemPtr;
}
