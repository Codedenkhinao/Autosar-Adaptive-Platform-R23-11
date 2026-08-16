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

#ifndef MDF_MDF_H_
#define MDF_MDF_H_

#include "ara/core/vector.h"

#include "cll_processor/com_link_processor.h"
#include "com_params/com_param_buffer.h"
#include "com_params/urid_table_impl.h"
#include "dpduapi/interface.h"
#include "mdf_types.h"
#include "module/module.h"

namespace mdf
{

/// @brief Structure to store references for the ComParams and URID table
struct ComParamTable
{
    std::shared_ptr<ComParamBuffer> comParams;
    std::shared_ptr<URIDTable> uridParams;
};

///
/// @brief Detects all known and accessible MVCI protocol modules
///
/// @return ara::core::Vector<pduapi::Module> return the available modules
///
ara::core::Vector<Module> detectMVCImodules();

///
/// @brief Create ComParams and URID tables, for the specified module Id and
/// ressource Id, based on the MDF initial configuration.
///
/// @param moduleTypeId The Module Typde Id (see MDF configuration)
/// @param resourceId The ressource Id managed by the module (see MDF
///        configuration)
/// @return mdf::ComParamTable Pointers to the ComParameter/URID objects or NULL
///         if the ModuleTypeId/RessourceId is not found
///
mdf::ComParamTable readInitialComParams(std::uint32_t moduleTypeId, std::uint32_t resourceId);

///
/// @brief Create the ComLinkProcessor for the given Module Type Id and
///        Ressource Id.
///        Currently this function supports only "UDS on CAN" communication.
///
/// @param moduleTypeId The Module Typde Id (see MDF configuration)
/// @param resourceId The ressource Id managed by the module (see MDF
///        configuration)
/// @return std::unique_ptr<ComLinkProcessor> Pointer to the created
///         ComLinkProcessor
///
std::unique_ptr<ComLinkProcessor> getComLinkProcessor(std::uint32_t moduleTypeId, std::uint32_t resourceId);

}  // namespace mdf

#endif  // MDF_MDF_H_
