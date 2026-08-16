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
#include "extraction/filesystem.h"
#include "extraction/lib_poco_zip_extractor.h"
#include "test_helper.h"
#include "ara/ucm/impl_type_actiontype.h"
#include "extraction/software_package_extractor.h"
#include "manifest_samples.h"

#include "parsing/software_package_parser_impl.h"
#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_package_manifest_parser.h"

using ::testing::Eq;
using ::testing::StrictMock;
using ::testing::_;
using ::testing::InSequence;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class SoftwarePackageTestFixture : public ::testing::Test
{
public:
    SoftwarePackageTestFixture()
    { }

    void SetUp() override
    {
        const auto sampleManifest = testdata::CreateSoftwarePackageManifestObject("Install", "APPLICATION_LAYER");
        SoftwarePackageParserStub pkgParserStub(sampleManifest);
        const auto parseResult = pkgParserStub.Parse(extractionDirectory);
        EXPECT_TRUE(parseResult.HasValue());
        swpackage_ = std::make_unique<SoftwarePackage>(parseResult.Value());
    }

    StrictMock<libs::FilesystemMock> fsMock_;
    StrictMock<libs::CryptoMock> cryptoMock_{fsMock_};
    const ara::core::String extractionDirectory = "TestApplUCM";
    const ActionType installType_ = ActionType::kInstall;
    std::unique_ptr<SoftwarePackage> swpackage_;
};

TEST_F(SoftwarePackageTestFixture, path_)
{
    EXPECT_EQ(swpackage_->path_, extractionDirectory);
}

TEST_F(SoftwarePackageTestFixture, GetActionType)
{
    EXPECT_EQ(swpackage_->swpManifest_.actionType_, ActionType::kInstall);
}

TEST_F(SoftwarePackageTestFixture, CheckConsistency)
{
    EXPECT_TRUE(swpackage_->CheckConsistency(cryptoMock_));
}

TEST_F(SoftwarePackageTestFixture, CheckConsistency_InvalidFileHashFormat)
{
    ara::core::String activationAction;
    ara::core::Map<ara::core::String, ara::core::String> files = swpackage_->swpManifest_.files_;
    const ara::core::String filename = "SWCL_MANIFEST.json";
    const ara::core::String hash
        = "4E51C8716216839074059961C67BA942E337A3652CDEEEF5BDCBB0C24F0D4A3A4E51C8716216839074059961C67BA942E337A3652CDE"
          "EEF5BDCBB0C24F0D4A3A";
    files[filename] = hash;
    const ara::core::String dummyStr;
    const ara::core::Vector<ara::core::String> dummyVec;

    const libs::Version dummyVersion("1.0.0");

    SoftwareClusterManifest swclManifest(dummyStr,
        dummyStr,
        dummyStr,
        dummyVersion,
        dummyStr,
        dummyStr,
        dummyStr,
        dummyStr,
        dummyVersion,
        dummyStr,
        dummyVec,
        dummyVec,
        files,
        dummyStr);
    SoftwareClusterMock swclMock(swclManifest, dummyStr);

    SoftwarePackage swpInvalidFileHashFormat(
        *createSwpManifest(installType_, dummyStr, files, dummyStr), extractionDirectory, swclMock);

    EXPECT_CALL(fsMock_, ReadFromFile(_, _)).WillOnce(Return(true));
    EXPECT_FALSE(swpInvalidFileHashFormat.CheckConsistency(cryptoMock_));
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
