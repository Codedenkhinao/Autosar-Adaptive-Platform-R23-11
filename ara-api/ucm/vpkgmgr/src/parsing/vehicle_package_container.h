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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_CONTAINER_H_
#define ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_CONTAINER_H_

#include "ara/log/logger.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"
#include <memory>
#include <cstring>
#include "extraction/filesystem.h"
#include "crypto/crypto.h"
#include "vpm_internal_info.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{
/// Class for handling VehiclePackageContainer
class VehiclePackageContainer
{
public:
    ///@brief Creates an instance of the VehiclePackageContainer.
    ///
    ///@param logPrefix logPrefix string
    ///@param log Logger object
    VehiclePackageContainer(ara::core::String const& logPrefix, log::Logger& log)
        : logPrefix_{logPrefix}
        , log_{log}
    { }
    ///@brief Validate the  header of VehiclePackageContainer.
    ///
    ///@param packageName Name of the VehiclePackageContainer
    ///@param info Info of the UCM Master
    ///@return return void if success otherwise error
    ara::core::Result<void> ValidateHeader(const ara::core::String& packageName, const VPMInternalInfo& info);

    ///@brief Decompress the VehiclePackageContainer
    ///
    ///@param outputFileName Decompressed output file name
    ///
    ///@return true if success otherwise false
    bool DecompressVehiclePackage(const ara::core::String& outputFileName);

    ///@brief Destroy the Vehicle Package Container object
    ~VehiclePackageContainer() = default;

private:
    ///@brief logPrefix string
    const ara::core::String& logPrefix_;
    ///@brief Logger object
    log::Logger& log_;
    ///@brief Magic string used to identify arvp packages
    const ara::core::String kMagicString_{"ARVP"};
    ///@brief Public key path
    const ara::core::String kPublicKey_{"/sysroot/etc/ssl/certs/packager_pub.pem"};
    ///@brief Size of the magic string
    const std::uint32_t kLenMagicStr_ = 4;
    ///@brief Size of authentication tag length
    const std::uint32_t kSizeAuthTagLen_ = 4;
    ///@brief container authentication tag
    ara::core::String authTag_{};
    ///@brief Offset to read the container
    std::uint32_t offSet_{0};
    ///@brief To store Compressed data
    ara::core::Vector<std::uint8_t> compressedData_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_PACKAGE_CONTAINER_H_
