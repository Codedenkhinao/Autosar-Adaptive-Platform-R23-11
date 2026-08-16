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

#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "memory"
#include "ara/com/internal/proxy/ara_proxy_base.h"
#include "ara/com/internal/proxy/proxy_factory.h"
#include "ara/com/internal/proxy/proxy_factory_wrapper.h"
#include "ara/ucm/impl_type_swpackageinfovectortype.h"
#include "ara/ucm/packagemanagement_proxy.h"
#include "ara/ucm/packagemanagement_common.h"
#include "parsing/vehicle_package_parser.h"
#include "ara/core/future.h"
#include "ara/core/promise.h"

// rapidjson
#include "rapidjson/writer.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/filereadstream.h"
#include "rapidjson/error/en.h"
#include <rapidjson/istreamwrapper.h>
#include "rapidjson/schema.h"
#include "rapidjson/document.h"

using testing::Return;
using testing::ByMove;
using testing::StrictMock;
using testing::ReturnRef;
using testing::_;
using testing::DoAll;
using testing::SaveArgPointee;
using testing::SaveArg;

namespace ara
{
namespace log
{
class Logger;
}
namespace ucm
{
namespace vpkgmgr
{

class VehiclePackageParserFixture : public ::testing::Test
{
public:
    void SetUp() override
    {
        parser_ = std::make_unique<VehiclePackageParser>(logPrefix, log);
    }

protected:
    const ara::core::String logPrefix;
    ara::log::Logger& log{
        ara::log::CreateLogger("TEST", "VehiclePackageManagerParser test", ara::log::LogLevel::kVerbose)};
    uint32_t swpToTransferToSubordinateCounter;
    uint32_t swpToProcessCounter;
    ara::core::Map<ara::core::String, TransferIdType> swpNameToTidForTransfer;
    std::unique_ptr<VehiclePackageParser> parser_;
};

TEST_F(VehiclePackageParserFixture, Dependency_check1)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test1.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check2)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test2.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check3)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test3.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check4)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test4.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "2.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check5)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test5.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check6)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test6.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check7)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test7.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check8)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test8.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check9)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test9.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check10)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test10.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check11)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test11.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check12)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test12.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "2.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check13)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test13.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check14)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test14.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check15)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test15.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check16)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test16.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;
    swclInfo.Name = "SwclSample";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check17)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test17.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;

    swclInfo.Name = "SwclSample";
    swclInfo.Version = "2.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    swclInfo.Name = "SwclMain";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check18)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test18.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;

    swclInfo.Name = "SwclSample";
    swclInfo.Version = "2.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    swclInfo.Name = "SwclMain";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(!vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

TEST_F(VehiclePackageParserFixture, Dependency_check19)
{
    const ara::core::String vpManifestPath = "/usr/var/apdtest/vpm/dependency_test19.arxml";
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;
    ara::ucm::SwClusterInfoVectorType SwInfoVector;
    ara::ucm::SwClusterInfoType swclInfo;

    swclInfo.Name = "SwclSample";
    swclInfo.Version = "2.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    swclInfo.Name = "SwclMain";
    swclInfo.Version = "1.0.0";
    swclInfo.State = static_cast<SwClusterStateType>(0);
    SwInfoVector.push_back(swclInfo);

    ucmIdClusterInfo_.emplace(std::make_pair("RadarFusionMachineUCM", SwInfoVector));
    ucmIdClusterInfo_.emplace(std::make_pair("UPAD", SwInfoVector));

    ara::core::Result<std::unique_ptr<VehiclePackage>> vehiclePackageParsed_
        = parser_->ParseVehiclePackage(vpManifestPath,
            swpNameToTidForTransfer,
            swpToTransferToSubordinateCounter,
            swpToProcessCounter,
            ucmIdClusterInfo_);
    EXPECT_TRUE(vehiclePackageParsed_.Value()->ValidateMissingDependency());
}

}  // namespace vpkgmgr
}  // namespace ucm
}  // namespace ara
