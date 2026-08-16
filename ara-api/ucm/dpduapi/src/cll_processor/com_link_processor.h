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

#ifndef CLL_PROCESSOR_COM_LINK_PROCESSOR_H_
#define CLL_PROCESSOR_COM_LINK_PROCESSOR_H_

#include <functional>
#include <memory>
#include "ara/core/vector.h"

#include "com_params/com_param_buffer.h"
#include "com_params/urid_table.h"
#include "com_primitive/com_primitive.h"
#include "dpduapi/interface.h"

/// @brief ComLinkProcessor
class ComLinkProcessor
{
public:
    typedef std::function<void(std::shared_ptr<PDU_EVENT_ITEM>)> CllEventHandlerType;
    virtual ~ComLinkProcessor() = default;

    /// @brief Register event handler to receive events
    virtual T_PDU_ERROR registerEventHandler(CllEventHandlerType eventHandler) = 0;

    /// @brief Connect com link processor
    /// @return Returns T_PDU_ERROR
    virtual T_PDU_ERROR connect(ComParamBuffer& comParams, URIDTable& uridTable) = 0;

    /// @brief Send comPrimitive
    /// @param cp comPrimitive to send
    /// @return Returns T_PDU_ERROR
    virtual T_PDU_ERROR send(std::shared_ptr<ComPrimitive> cp) = 0;

    /// @brief Disconnect com link processor
    /// @return Returns T_PDU_ERROR
    virtual T_PDU_ERROR disconnect() = 0;
};

#endif  // CLL_PROCESSOR_COM_LINK_PROCESSOR_H_
