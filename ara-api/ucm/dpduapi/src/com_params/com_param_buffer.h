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

#ifndef COM_PARAMS_COM_PARAM_BUFFER_H_
#define COM_PARAMS_COM_PARAM_BUFFER_H_

#include <cstdint>
#include <memory>

#include "dpduapi/interface.h"

#include "com_params/com_param_dictionary.h"

/// @brief Communication Parameter Buffer
class ComParamBuffer : public ComParamDictionary
{
public:
    ///
    /// @brief Set ComParam based on the given PDU_PARAM_ITEM structure.
    ///
    /// @param param reference to PDU_PARAM_ITEM structure to be set
    /// @return true if the ComParam is successfully set.
    /// @return false if the ComParam Id is invalid or the paramType is different
    ///         than UNUM32
    ///
    virtual bool setComParam(const PDU_PARAM_ITEM& param) = 0;

    ///
    /// @brief Get a ComParam based on its Id.
    ///
    /// @param paramId ComParam Id
    /// @return pointer to the filled PDU_PARAM_ITEM structure or Null pointer if
    ///         the ParamId is invalid.
    ///
    virtual std::shared_ptr<PDU_PARAM_ITEM> getComParam(UNUM32 paramId) const = 0;
};

#endif  // COM_PARAMS_COM_PARAM_BUFFER_H_
