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

#include "boost/property_tree/ptree.hpp"
#include "parsing/software_package_manifest_parser.h"
#include "parsing/software_package_manifest.h"
#include "test_helper.h"
#include "manifest_samples.h"
#include "ara/core/string.h"
#include <algorithm>

using ::testing::Eq;
using ::testing::SetArgReferee;
using ::testing::DoAll;
using ::testing::StrictMock;
using boost::property_tree::ptree;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class SoftwarePackageManifestParserFixture : public ::testing::Test
{
public:
    SoftwarePackageManifestParserFixture()
    {
        sampleManifest_ = testdata::CreateSoftwarePackageManifest("Install", "APPLICATION_LAYER");
    }

    SoftwarePackageManifestParser parser_;
    ptree sampleManifest_;
    const ara::core::String sampleManifestPath_ = "manifest.json";
    StrictMock<libs::FilesystemMock> fsMock_;
};

TEST_F(SoftwarePackageManifestParserFixture, ParseFromPTree)
{
    const auto parseResult = parser_.Parse(sampleManifest_);
    ASSERT_TRUE(parseResult.HasValue());
    EXPECT_EQ(parseResult.Value().actionType_, ActionType::kInstall);
}

TEST_F(SoftwarePackageManifestParserFixture, ParseFromFile)
{
    EXPECT_CALL(fsMock_, ParsePtreeFromFile(Eq(sampleManifestPath_), _))
        .WillOnce(DoAll(SetArgReferee<1>(sampleManifest_), Return(true)));
    const auto parseResult = parser_.ParseFromFile(sampleManifestPath_, fsMock_);
    ASSERT_TRUE(parseResult.HasValue());
    EXPECT_EQ(parseResult.Value().actionType_, ActionType::kInstall);
}

TEST_F(SoftwarePackageManifestParserFixture, ParseWithInvalidActionType)
{
    const ptree invalidManifest = testdata::CreateSoftwarePackageManifest("WrongAction", "APPLICATION_LAYER");
    const auto parseResult = parser_.Parse(invalidManifest);
    ASSERT_FALSE(parseResult.HasValue());
    EXPECT_EQ(parseResult.Error(), UcmErrorsErrc::kInvalidPackageManifest);
}

TEST_F(SoftwarePackageManifestParserFixture, ParseWithPlatformCoreRemoval)
{
    const ptree invalidManifest = testdata::CreateSoftwarePackageManifest("Remove", "PLATFORM_CORE");
    const auto parseResult = parser_.Parse(invalidManifest);
    ASSERT_FALSE(parseResult.HasValue());
    EXPECT_EQ(parseResult.Error(), UcmErrorsErrc::kSwclRemovalDenied);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
