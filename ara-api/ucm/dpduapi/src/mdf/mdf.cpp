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

#include <functional>

#include "cll_processor/uds_on_can_link_processor.h"
#include "mdf.h"

namespace mdf
{
namespace id
{

/// @brief ComParams Ids
enum E_COMPARAM_IDS
{
    CP_P2Max = 1000,
    CP_CanPhysReqId,
    CP_CanRespUSDTId
};

/// @brief Bus Type Ids
enum E_BUS_TYPE_IDS
{
    BusCAN = 4
};

/// @brief Protocol Ids
enum E_PROTOCL_IDS
{
    UDS_Protocol = 40
};

/// @brief Resource Ids
enum E_RSC_IDS
{
    DwCAN1 = 50
};

/// @brief Module Type Ids
enum E_MODULE_TYPE_IDS
{
    VCImoduleDemo = 115,
    VCImoduleDummy
};

}  // namespace id
}  // namespace mdf

namespace
{

//------------------------------------------------------------------------------
// List here all the Communication Parameters
//------------------------------------------------------------------------------

constexpr std::uint32_t CP_P2Max_default = 1000;  // in ms
constexpr std::uint32_t CP_CanPhysReqId_default = 0x123;
constexpr std::uint32_t CP_CanRespUSDTId_default = 0x321;

/// @brief CP_P2Max ComParam
const mdf::ComParam CP_P2Max{{mdf::id::CP_P2Max, "CP_P2Max", "P2Max timer"},
    PDU_PT_UNUM32,
    PDU_PC_TIMING,
    &CP_P2Max_default};

/// @brief CP_CanPhysReqId ComParam
const mdf::ComParam CP_CanPhysReqId{
    {mdf::id::CP_CanPhysReqId, "CP_CanPhysReqId", "CAN ID for physical address transmit"},
    PDU_PT_UNUM32,
    PDU_PC_UNIQUE_ID,
    &CP_CanPhysReqId_default};

/// @brief CP_CanRespUSDTId ComParam
const mdf::ComParam CP_CanRespUSDTId{
    {mdf::id::CP_CanRespUSDTId, "CP_CanRespUSDTId", "CAN ID for physical address reception"},
    PDU_PT_UNUM32,
    PDU_PC_UNIQUE_ID,
    &CP_CanRespUSDTId_default};

//------------------------------------------------------------------------------
// List here all the supported resources (Protocols and Bus Types)
//------------------------------------------------------------------------------

/// @uptrace{SWS_VUCM_01123, 24062867bc9c5ad7f9a4eac7c302c7925afb9ed9}
/// @brief CAN Bus definition
const mdf::Bustype CANBus{{mdf::id::BusCAN, "ISO_11898_2_CAN", "CAN according to ISO 11898"}, {}};

/// @uptrace{SWS_VUCM_01124, d67765f909eaa306ec12326fabafa284f3f04000}
/// @brief UDS on CAN Protocol
const mdf::Protocol UDSonCAN{{mdf::id::UDS_Protocol, "ISO_15765_3_on_ISO_15765_2", "UDS on CAN"},
    {{&CP_P2Max, nullptr}, {&CP_CanPhysReqId, nullptr}, {&CP_CanRespUSDTId, nullptr}}};

/// @uptrace{SWS_VUCM_01122, 38d2e0614ffa201cd3f6553392484c4062558cb8}
/// @brief Dual Wire CAN resource definition
const mdf::Resource DW_CAN_1{{mdf::id::DwCAN1, "DW_CAN_1", "Dual Wire CAN on pins 1 and 2"}, &CANBus, &UDSonCAN};

//------------------------------------------------------------------------------
// List here all the supported VCI modules
//------------------------------------------------------------------------------

/// @brief Available modules
const ara::core::Vector<mdf::Moduletype> g_availableModules{
    //  ModuleType Id            Module name         Module Description List of
    //  handled resources
    {{mdf::id::VCImoduleDemo, "VCImoduleDemo", "AUTOSAR Demonstrator MVCI protocol module"}, {&DW_CAN_1}},
    {{mdf::id::VCImoduleDummy, "VCImoduleDummy", "Dummy module for testing purposes only"}, {&DW_CAN_1}}};

}  // namespace

ara::core::Vector<Module> mdf::detectMVCImodules()
{
    ara::core::Vector<Module> modules;
    for (const auto& availableModule : g_availableModules) {
        modules.emplace_back(availableModule.id, availableModule.shortName, availableModule.description);
    }
    return modules;
}

mdf::ComParamTable mdf::readInitialComParams(std::uint32_t moduleTypeId, std::uint32_t resourceId)
{

    // Identify the Module
    auto moduleIt = std::find_if(g_availableModules.begin(), g_availableModules.end(), [&moduleTypeId](const auto& m) {
        return m.id == moduleTypeId;
    });
    if (moduleIt == g_availableModules.end())
        return {nullptr, nullptr};
    // Identify the Module resource
    auto resIt = std::find_if(moduleIt->resources.begin(), moduleIt->resources.end(), [&resourceId](const auto& r) {
        return r->id == resourceId;
    });
    if (resIt == moduleIt->resources.end())
        return {nullptr, nullptr};
    // create and init the ComParam and URID tables for the identified module
    // resources
    auto comParams = std::make_shared<ComParamBufferImpl>();

    URIDTableEntryImpl tableEntry;

    for (const auto& prmRef : (*resIt)->protocol->comParamRefs) {
        const auto prm = prmRef.comParam;
        if (PDU_PC_UNIQUE_ID != prm->ComParamClass) {
            comParams->addComParam(
                prm->id, prm->shortName, prm->ComParamDataType, prm->ComParamClass, prm->pComParamData);
        } else {
            tableEntry.addComParam(
                prm->id, prm->shortName, prm->ComParamDataType, prm->ComParamClass, prm->pComParamData);
        }
    }
    auto uridParams = std::make_shared<URIDTableImpl>(std::move(tableEntry));

    return {comParams, uridParams};
}

std::unique_ptr<ComLinkProcessor> mdf::getComLinkProcessor(std::uint32_t moduleTypeId, std::uint32_t resourceId)
{
    // Identify the Module
    auto moduleIt = std::find_if(g_availableModules.begin(), g_availableModules.end(), [&moduleTypeId](const auto& m) {
        return m.id == moduleTypeId;
    });
    if (moduleIt == g_availableModules.end()) {
        return {};
    }
    // Identify the Module resource
    auto resIt = std::find_if(moduleIt->resources.begin(), moduleIt->resources.end(), [&resourceId](const auto& r) {
        return r->id == resourceId;
    });
    if (resIt == moduleIt->resources.end()) {
        return {};
    }

    if ((*resIt)->protocol->shortName == "ISO_15765_3_on_ISO_15765_2") {
        return std::make_unique<UDSonCANLinkProcessor>();
    }

    return {};
}
