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

#ifndef COM_PARAMS_URID_TABLE_IMPL_H_
#define COM_PARAMS_URID_TABLE_IMPL_H_

#include "ara/core/vector.h"

#include "com_params/urid_table.h"
#include "com_params/urid_table_entry_impl.h"

/// @brief URID Table implementation
class URIDTableImpl final : public URIDTable
{
public:
    /// @copybrief URIDTable::empty()
    /// @copydetails URIDTable::empty()
    bool empty() const override;
    const URIDTableEntry& operator[](std::size_t pos) const override;

    /// @copybrief URIDTable::getTableItem()
    /// @copydetails URIDTable::getTableItem()
    std::shared_ptr<PDU_UNIQUE_RESP_ID_TABLE_ITEM> getTableItem() const override;
    bool set(const PDU_UNIQUE_RESP_ID_TABLE_ITEM& tableItem) override;

    /// @copybrief URIDTable::URIDTableImpl()
    /// @copydetails URIDTable::URIDTableImpl()
    explicit URIDTableImpl(URIDTableEntryImpl&& entry);

private:
    /// @brief URID table entries
    ara::core::Vector<URIDTableEntryImpl> entries_;
};

#endif  // COM_PARAMS_URID_TABLE_IMPL_H_
