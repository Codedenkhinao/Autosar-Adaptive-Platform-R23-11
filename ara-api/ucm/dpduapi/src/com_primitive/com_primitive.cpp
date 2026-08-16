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

#include <iterator>

#include "com_primitive.h"
#include "logging/logging.h"

namespace
{
UNUM32 getAvailableCopHandle()
{
    static UNUM32 currentHandle{0};
    return currentHandle++;
}
}  // namespace

ComPrimitive::ComPrimitive(T_PDU_COPT uiCoPType,
    UNUM32 uiCoPDataSize,
    UNUM8* pCoPData,
    const PDU_COP_CTRL_DATA* pCopCtrlData,
    void* pCoPTag)
    : type_(uiCoPType)
    , data_(pCoPData, pCoPData + uiCoPDataSize)
    , tag_(pCoPTag)
    , hCoP_(getAvailableCopHandle())
{
    // we only need these values from pCopCtrlData
    ctrlData_.NumSendCycles = pCopCtrlData->NumSendCycles;
    ctrlData_.NumReceiveCycles = pCopCtrlData->NumReceiveCycles;
}

const PDU_COP_CTRL_DATA& ComPrimitive::getCtrlData() const
{
    return ctrlData_;
}

T_PDU_COPT ComPrimitive::getType() const
{
    return type_;
}

UNUM32 ComPrimitive::getHandle() const
{
    return hCoP_;
}

void* ComPrimitive::getTag() const
{
    return tag_;
}

const ara::core::Vector<UNUM8>& ComPrimitive::data()
{
    return data_;
}

std::shared_ptr<ComPrimitive> ComPrimitive::create(T_PDU_COPT uiCoPType,
    UNUM32 uiCoPDataSize,
    UNUM8* pCoPData,
    const PDU_COP_CTRL_DATA* pCopCtrlData,
    void* pCoPTag)
{
    return std::make_shared<MakeSharedEnabler>(uiCoPType, uiCoPDataSize, pCoPData, pCopCtrlData, pCoPTag);
}

void ComPrimitive::execute()
{
    if (state_ == ComPrimitiveState::kIdle)
        state_ = ComPrimitiveState::kExecuting;
}

void ComPrimitive::finish()
{
    if (state_ == ComPrimitiveState::kExecuting)
        state_ = ComPrimitiveState::kFinished;
}

E_PDU_STATUS ComPrimitive::getPduStatus() const
{
    switch (state_) {
    case ComPrimitiveState::kIdle:
        return PDU_COPST_IDLE;
    case ComPrimitiveState::kExecuting:
        return PDU_COPST_EXECUTING;
    case ComPrimitiveState::kFinished:
        return PDU_COPST_FINISHED;
    default:
        PduApiLogger::LogError() << "ComPrimitive has unknown state";
        throw std::logic_error("Unknown state for com primitive");
    }
}
