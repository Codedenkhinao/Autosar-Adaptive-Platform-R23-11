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
#include "test_helper.h"

#include "parsing/software_package_manifest.h"
#include "parsing/software_package_parser_impl.h"
#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_package_manifest_parser.h"

using ::testing::Eq;
using ::testing::StrictMock;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

class SoftwarePackageFileFixture : public ::testing::Test
{
public:
    SoftwarePackageFileFixture() noexcept
        : swpkgParser_{std::make_unique<SoftwarePackageParserImpl>(cryptoMock_,
            swclManifestParserMock_,
            swpkgManifestParserMock_)}
        , dummyVersion{"1.0.0"}
        , swpkgManifest_{actionType,
              dummy,
              dummy,
              dummy,
              dummy,
              dummy,
              dummyVersion,
              dummy,
              dummy,
              dummy,
              dummy,
              dummy,
              dummy,
              files,
              dummy}
        , swclManifest_{dummy,
              dummy,
              dummy,
              dummyVersion,
              dummy,
              dummy,
              dummy,
              dummy,
              dummyVersion,
              dummy,
              dummyVec,
              dummyVec,
              files,
              dummy}
    { }

    const ara::core::String dummy;
    const ara::core::Vector<ara::core::String> dummyVec;
    const ActionType actionType{ActionType::kInstall};
    const ara::core::Map<ara::core::String, ara::core::String> files = {{"test", ""}};
    const ara::core::String swpkgManifestPath_ = "/SWPKG_MANIFEST.json";
    const ara::core::String swpkgManifestSigPath_ = "/SWPKG_MANIFEST.sig";
    const ara::core::String swclManifestPath_ = "/SWCL_MANIFEST.json";
    const ara::core::String swclManifestSigPath_ = "/SWCL_MANIFEST.sig";

    StrictMock<libs::FilesystemMock> fsMock_;
    StrictMock<libs::CryptoMock> cryptoMock_{fsMock_};
    StrictMock<SoftwareClusterManifestParserMock> swclManifestParserMock_;
    StrictMock<SoftwarePackageManifestParserMock> swpkgManifestParserMock_;

    std::unique_ptr<SoftwarePackageParserImpl> swpkgParser_;
    const libs::Version dummyVersion;
    SoftwarePackageManifest swpkgManifest_;
    SoftwareClusterManifest swclManifest_;
};

TEST_F(SoftwarePackageFileFixture, ValidFiles)
{
    EXPECT_CALL(swpkgManifestParserMock_, ParseFromFile(swpkgManifestPath_, _)).WillOnce(Return(swpkgManifest_));

    EXPECT_CALL(fsMock_, DoesFileExist(swpkgManifestSigPath_)).WillOnce(Return(true));
    EXPECT_CALL(cryptoMock_, VerifyMessage(dummy, swpkgManifestPath_, swpkgManifestSigPath_)).WillOnce(Return(true));

    EXPECT_CALL(swclManifestParserMock_, ParseFromFile(swclManifestPath_, _)).WillOnce(Return(swclManifest_));

    EXPECT_CALL(fsMock_, DoesFileExist(swclManifestSigPath_)).WillOnce(Return(true));
    EXPECT_CALL(cryptoMock_, VerifyMessage(dummy, swclManifestPath_, swclManifestSigPath_)).WillOnce(Return(true));

    const ara::core::Vector<ara::core::String> filesRecursive = {"/test"};
    EXPECT_CALL(fsMock_, GetFilesRecursive(dummy)).WillOnce(Return(filesRecursive));

    const ara::core::Vector<ara::core::String> filesRecursiveRelative = {"test"};
    EXPECT_CALL(fsMock_, GetFilesRecursiveRelative(dummy)).WillOnce(Return(filesRecursiveRelative));

    EXPECT_TRUE(swpkgParser_->Parse(dummy));
}

TEST_F(SoftwarePackageFileFixture, InvalidExtraFile)
{
    EXPECT_CALL(swpkgManifestParserMock_, ParseFromFile(swpkgManifestPath_, _)).WillOnce(Return(swpkgManifest_));

    EXPECT_CALL(fsMock_, DoesFileExist(swpkgManifestSigPath_)).WillOnce(Return(true));
    EXPECT_CALL(cryptoMock_, VerifyMessage(dummy, swpkgManifestPath_, swpkgManifestSigPath_)).WillOnce(Return(true));

    EXPECT_CALL(swclManifestParserMock_, ParseFromFile(swclManifestPath_, _)).WillOnce(Return(swclManifest_));

    EXPECT_CALL(fsMock_, DoesFileExist(swclManifestSigPath_)).WillOnce(Return(true));
    EXPECT_CALL(cryptoMock_, VerifyMessage(dummy, swclManifestPath_, swclManifestSigPath_)).WillOnce(Return(true));

    const ara::core::Vector<ara::core::String> filesRecursive = {"/test"};
    EXPECT_CALL(fsMock_, GetFilesRecursive(dummy)).WillOnce(Return(filesRecursive));

    const ara::core::Vector<ara::core::String> filesRecursiveRelative = {"test", "extra"};
    EXPECT_CALL(fsMock_, GetFilesRecursiveRelative(dummy)).WillOnce(Return(filesRecursiveRelative));

    const auto parseResult = swpkgParser_->Parse(dummy);
    EXPECT_FALSE(parseResult.HasValue());
    EXPECT_EQ(parseResult.Error(), UcmErrorsErrc::kPackageInconsistent);
}

TEST_F(SoftwarePackageFileFixture, InvalidMissingFile)
{
    EXPECT_CALL(swpkgManifestParserMock_, ParseFromFile(swpkgManifestPath_, _)).WillOnce(Return(swpkgManifest_));

    EXPECT_CALL(fsMock_, DoesFileExist(swpkgManifestSigPath_)).WillOnce(Return(true));
    EXPECT_CALL(cryptoMock_, VerifyMessage(dummy, swpkgManifestPath_, swpkgManifestSigPath_)).WillOnce(Return(true));

    EXPECT_CALL(swclManifestParserMock_, ParseFromFile(swclManifestPath_, _)).WillOnce(Return(swclManifest_));

    EXPECT_CALL(fsMock_, DoesFileExist(swclManifestSigPath_)).WillOnce(Return(true));
    EXPECT_CALL(cryptoMock_, VerifyMessage(dummy, swclManifestPath_, swclManifestSigPath_)).WillOnce(Return(true));

    const ara::core::Vector<ara::core::String> filesRecursive;
    EXPECT_CALL(fsMock_, GetFilesRecursive(dummy)).WillOnce(Return(filesRecursive));

    const auto parseResult = swpkgParser_->Parse(dummy);
    EXPECT_FALSE(parseResult.HasValue());
    EXPECT_EQ(parseResult.Error(), UcmErrorsErrc::kPackageInconsistent);
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
