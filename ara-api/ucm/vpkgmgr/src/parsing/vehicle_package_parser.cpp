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

#include <memory>
#include "vehicle_package_parser.h"
#include "vehicle_package.h"
#include "ara/log/logger.h"
#include "boost/property_tree/json_parser.hpp"
#include "boost/property_tree/xml_parser.hpp"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

ara::core::Result<std::unique_ptr<VehiclePackage>> VehiclePackageParser::ParseVehiclePackage(
    const ara::core::String vpManifestPath,
    const ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForTransfer,
    std::atomic_uint32_t& swpToTransferToSubordinateCounter,
    std::atomic_uint32_t& swpToProcessCounter,
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo)
{
    boost::property_tree::ptree manifestTree;
    try {
        boost::property_tree::read_xml(
            vpManifestPath.c_str(), manifestTree, boost::property_tree::xml_parser::trim_whitespace);
    } catch (const boost::property_tree::file_parser_error& error) {
        const ara::core::String msg = "Error reading manifest at" + vpManifestPath + " :" + error.what();
        log_.LogError() << logPrefix_ << "Error in parsing ARXML" << msg;
        return ara::core::Result<std::unique_ptr<VehiclePackage>>::FromError(VUcmErrc::kInvalidPackageManifest);
    }

    return std::make_unique<VehiclePackage>(manifestTree,
        swpNameToTidForTransfer,
        swpToTransferToSubordinateCounter,
        swpToProcessCounter,
        ucmIdClusterInfo,
        logPrefix_,
        log_);
}
VehiclePackageParser::~VehiclePackageParser() = default;

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
