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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_PARSER_H_
#define ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_PARSER_H_

#include "ara/core/string.h"
#include "vehicle_package.h"
#include <memory>

namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace vpkgmgr
{

/// @brief Parser for a vehicle package.
///
/// This class encodes how a vehicle package is represented on the filesystem
/// which is implementation specific (not specified).
///
class VehiclePackageParser
{
public:
    VehiclePackageParser(ara::core::String const& logPrefix, log::Logger& log)
        : logPrefix_{logPrefix}
        , log_{log}
    { }

    virtual ~VehiclePackageParser();

    virtual ara::core::Result<std::unique_ptr<VehiclePackage>> ParseVehiclePackage(
        const ara::core::String vpManifestPath,
        const ara::core::Map<ara::core::String, ara::ucm::TransferIdType>& swpNameToTidForTransfer,
        std::atomic_uint32_t& swpToTransferToSubordinateCounter,
        std::atomic_uint32_t& swpToProcessCounter,
        ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo);

private:
    const ara::core::String logPrefix_;
    log::Logger& log_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_PARSER_H_
