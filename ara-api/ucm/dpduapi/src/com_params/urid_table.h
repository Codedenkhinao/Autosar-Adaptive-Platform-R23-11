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

#ifndef COM_PARAMS_URID_TABLE_H_
#define COM_PARAMS_URID_TABLE_H_

#include "dpduapi/interface.h"
#include "urid_table_entry.h"

/// @brief Unique Response Identifier Table
class URIDTable
{
public:
    virtual ~URIDTable() = default;

    ///
    /// @brief Check if there is an entry in the URID table.
    ///
    /// @return true if there is no entry in the URID table.
    /// @return false if there is one or more entries in the URID table.
    ///
    virtual bool empty() const = 0;
    virtual const URIDTableEntry& operator[](std::size_t pos) const = 0;

    ///
    /// @brief Create the URID Table (PDU_UNIQUE_RESP_ID_TABLE_ITEM structure).
    ///
    /// @return pointer to the PDU_UNIQUE_RESP_ID_TABLE_ITEM structure.
    ///
    virtual std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM> getTableItem() const = 0;

    ///
    /// @brief Set an URID Table entry
    ///
    /// @return true if the URID Table entry is successfully set.
    /// @return false if Wrong number of com parameters is provided or a com
    ///         parameter not supported by the protocol
    ///
    virtual bool set(const PDU_UNIQUE_RESP_ID_TABLE_ITEM&) = 0;
};

#endif  // COM_PARAMS_URID_TABLE_H_
