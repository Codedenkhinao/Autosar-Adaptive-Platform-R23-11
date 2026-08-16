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

#ifndef COM_PARAMS_COM_PARAM_DICTIONARY_H_
#define COM_PARAMS_COM_PARAM_DICTIONARY_H_

#include <memory>
#include "ara/core/string_view.h"
#include <variant>

#include "dpduapi/interface.h"

using BYTEFIELD_PTR = std::shared_ptr<const PDU_PARAM_BYTEFIELD_DATA>;
using STRUCTFIELD_PTR = std::shared_ptr<const PDU_PARAM_STRUCTFIELD_DATA>;
using LONGFIELD_PTR = std::shared_ptr<const PDU_PARAM_LONGFIELD_DATA>;

using ComParamData
    = std::variant<UNUM8, SNUM8, UNUM16, SNUM16, UNUM32, SNUM32, BYTEFIELD_PTR, STRUCTFIELD_PTR, LONGFIELD_PTR>;

/// @brief ComParamDictionary
class ComParamDictionary
{
public:
    virtual ~ComParamDictionary() = default;

    ///
    /// @brief Get the ComParam based on its name.
    ///
    /// @param name ComParam name (e.g, CP_P2Max)
    /// @return ComParam value
    ///
    virtual ComParamData getComParamByName(ara::core::StringView name) const = 0;
};

#endif  // COM_PARAMS_COM_PARAM_DICTIONARY_H_
