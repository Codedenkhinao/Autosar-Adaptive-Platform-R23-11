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

#ifndef COM_PARAMS_COM_PARAM_BUFFER_IMPL_H_
#define COM_PARAMS_COM_PARAM_BUFFER_IMPL_H_

#include "com_param_buffer.h"
#include <list>
#include "ara/core/map.h"
#include "ara/core/string.h"

/// @brief Communication Parameter Buffer implementation
class ComParamBufferImpl final : public ComParamBuffer
{
public:
    /// @copybrief ComParamBuffer::setComParam()
    /// @copydetails ComParamBuffer::setComParam()
    bool setComParam(const PDU_PARAM_ITEM& param) override;

    /// @copybrief ComParamBuffer::getComParam()
    /// @copydetails ComParamBuffer::setComParam()
    std::shared_ptr<PDU_PARAM_ITEM> getComParam(UNUM32 paramId) const override;

    /// @copybrief ComParamDictionary::getComParamByName
    /// @copydetails ComParamDictionary::getComParamByName
    ComParamData getComParamByName(ara::core::StringView name) const override;

    ///
    /// @brief Add a ComParam to the ComParams list (@params_)
    ///
    /// @param id ComParam Id
    /// @param name ComParam name
    /// @param paramType ComParam Type
    /// @param paramClass ComParam Class
    /// @param data ComParam value
    /// @return true if the ComParam is successfully added.
    ///         false if the ComParam Id/name is invalid or the paramType is
    ///         different than UNUM32
    ///
    bool addComParam(UNUM32 id,
        const ara::core::String& name,
        T_PDU_PT paramType,
        T_PDU_PC paramClass,
        const void* data);

    ///
    /// @brief Get the number of the ComParams.
    ///
    /// @return number of the ComParams
    std::size_t size() const;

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
    ara::core::String getComParamNameById(UNUM32 paramId) const;

    /// @brief ComParam Key (Comparam Id and name)
    struct ParamKey
    {
        UNUM32 id;
        ara::core::String name;
    };

    /// @brief ComParam Type and Class
    struct ComParameter
    {
        const T_PDU_PT paramType;
        const T_PDU_PC paramClass;
        ComParamData data;
    };

    /// @brief ComParamKey compare
    struct cmpParamKey
    {
        bool operator()(const ParamKey& a, const ParamKey& b) const
        {
            if (a.id == b.id || a.name == b.name)
                return false;
            return (a.id < b.id) || (a.name < b.name);
        }
    };

    using const_iterator = ara::core::Map<ParamKey, ComParameter, cmpParamKey>::const_iterator;
    const_iterator cbegin() const
    {
        return params_.cbegin();
    }

    const_iterator cend() const
    {
        return params_.cend();
    }

private:
    /// @brief List of ComParams
    ara::core::Map<ParamKey, ComParameter, cmpParamKey> params_;
};

#endif  // COM_PARAMS_COM_PARAM_BUFFER_IMPL_H_
