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

#ifndef COM_PARAMS_URID_TABLE_ENTRY_IMPL_H_
#define COM_PARAMS_URID_TABLE_ENTRY_IMPL_H_

#include <memory>

#include "com_params/com_param_buffer_impl.h"
#include "com_params/urid_table_entry.h"

/// @brief Unique Response ID Table Entry implementation
class URIDTableEntryImpl final : public URIDTableEntry
{
public:
    explicit URIDTableEntryImpl(UNUM32 uniqueRespIdentifier = PDU_ID_UNDEF);

    /// @brief Unique Response Identifier
    UNUM32 uniqueRespIdentifier() const override;

    /// @copybrief ComParamDictionary::getComParamByName
    /// @copydetails ComParamDictionary::getComParamByName
    ComParamData getComParamByName(ara::core::StringView name) const override;

    ///
    /// @brief Get a ComParam ,based on its Id, from the URID table.
    ///
    /// @param paramId ComParam Id
    /// @return pointer to the filled PDU_PARAM_ITEM structure or Null pointer if
    ///         the ParamId is invalid.
    ///
    std::shared_ptr<PDU_PARAM_ITEM> getComParam(UNUM32 paramId) const;

    ///
    /// @brief Add a ComParam to the URID table (@paramBuffer_)
    ///
    /// @param id ComParam Id
    /// @param name ComParam name
    /// @param paramType ComParam Type
    /// @param paramClass ComParam Class
    /// @param data ComParam value
    /// @return true if the ComParam is successfully added.
    ///         false if the parameter class is different than PDU_PC_UNIQUE_ID
    ///
    bool addComParam(UNUM32 id,
        const ara::core::String& name,
        T_PDU_PT paramType,
        T_PDU_PC paramClass,
        const void* data);

    std::size_t size() const;
    ara::core::String getComParamNameById(UNUM32 paramId) const;

    using const_iterator = ComParamBufferImpl::const_iterator;
    const_iterator cbegin() const
    {
        return paramBuffer_->cbegin();
    }

    const_iterator cend() const
    {
        return paramBuffer_->cend();
    }

private:
    /// @brief Unique Response Identifier
    UNUM32 uniqueRespIdentifier_;

    /// @brief URID table
    std::unique_ptr<ComParamBufferImpl> paramBuffer_;
};

#endif  // COM_PARAMS_URID_TABLE_ENTRY_IMPL_H_
