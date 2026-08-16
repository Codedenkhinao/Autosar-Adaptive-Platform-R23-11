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

#ifndef COM_PRIMITVE_COP_EVENT_H_
#define COM_PRIMITVE_COP_EVENT_H_

#include <memory>

#include "com_primitive.h"
#include "dpduapi/interface.h"

namespace copEvent
{
/// @brief Create a ComPrimitve status event
/// @param cp ComPrimitive for which the status event shall be created
/// @param copStatus status of event
/// @return shared_ptr to created PDU_EVENT_ITEM
std::shared_ptr<PDU_EVENT_ITEM> createCoPStatusEvent(std::shared_ptr<ComPrimitive> cp, T_PDU_STATUS copStatus);

/// @brief Create a ComPrimitve result event
/// @param cp ComPrimitive for which the result event shall be created
/// @param buffer buffer holding the result data
/// @param size size of the result data in byte
/// @return shared_ptr to created PDU_EVENT_ITEM
std::shared_ptr<PDU_EVENT_ITEM> createCoPResultEvent(std::shared_ptr<ComPrimitive> cp, UNUM8* buffer, UNUM32 size);

/// @brief Create a ComPrimitve error event
/// @param cp ComPrimitive for which the error event shall be created
/// @param copError error of event
/// @return shared_ptr to created PDU_EVENT_ITEM
std::shared_ptr<PDU_EVENT_ITEM> createCoPErrorEvent(std::shared_ptr<ComPrimitive> cp, T_PDU_ERR_EVT copError);
}  // namespace copEvent

#endif  // COM_PRIMITVE_COP_EVENT_H_
