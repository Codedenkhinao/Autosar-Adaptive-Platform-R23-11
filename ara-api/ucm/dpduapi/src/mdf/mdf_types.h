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

#ifndef MDF_MDF_TYPES_H_
#define MDF_MDF_TYPES_H_

namespace mdf
{

// MDF elements definition based on ISO 22900-2:2017/F.2.4

/// @brief PDU object
struct PduObject
{
    const std::uint32_t id;
    const ara::core::String shortName;
    const ara::core::String description;
};

/// @brief ComParam element
struct ComParam : public PduObject
{
    const T_PDU_PT ComParamDataType;
    const T_PDU_PC ComParamClass;
    const void* pComParamData;
};

/// @brief ComParamReference element
struct ComParamRef
{
    const ComParam* comParam;
    const void* defaultValue;
};

/// @brief Protocol element
struct Protocol : public PduObject
{
    ara::core::Vector<ComParamRef> comParamRefs;
};

/// @brief BusType element
struct Bustype : public PduObject
{
    ara::core::Vector<ComParamRef> comParamRefs;
};

/// @brief Ressource element
struct Resource : public PduObject
{
    const Bustype* bus;
    const Protocol* protocol;
};

/// @brief ModuleType element
struct Moduletype : public PduObject
{
    ara::core::Vector<const Resource*> resources;
};

}  // namespace mdf

#endif  // MDF_MDF_TYPES_H_
