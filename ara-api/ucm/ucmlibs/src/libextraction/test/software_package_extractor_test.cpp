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
#include "test-helpers/test_helper.h"
#include "extraction/filesystem.h"
#include "extraction/lib_poco_zip_extractor.h"
#include "Poco/Zip/Compress.h"

using ::testing::Eq;
using ::testing::StrictMock;
using ::testing::Return;
using ::testing::InSequence;
using ::testing::_;

namespace ara
{
namespace ucm
{
namespace libs
{

class SoftwarePackageExtractorFixture : public ::testing::Test
{
public:
    SoftwarePackageExtractorFixture()
        : packageExtractor_(std::make_unique<LibPocoZipExtractor>(fsMock_))
    { }

    void SetUp() override
    {
        CreateDummyArchive();
    }
    void TearDown() override
    {
        boost::filesystem::remove_all(testPath.c_str());
        boost::filesystem::remove(testArchivePath.c_str());

        if (boost::filesystem::exists(testArchivePath.c_str()) || boost::filesystem::exists(testPath.c_str())) {
            FAIL();
        }
    }

    std::unique_ptr<SoftwarePackageExtractor> packageExtractor_;
    StrictMock<libs::FilesystemMock> fsMock_;
    const ara::core::String testPath = "software_package_extractor";
    const ara::core::String testArchivePath = testPath + ".zip";
    static constexpr const char* const id = "swp1";
    const ara::core::String testExtractionPath = testPath + "/" + id;
    const ara::core::String testBinDirectory = testPath + "/bin";
    void CreateDummyArchive();
};

void SoftwarePackageExtractorFixture::CreateDummyArchive()
{
    boost::filesystem::create_directories(testBinDirectory.c_str());
    ara::core::String binaryFilePath = testBinDirectory + "/app";
    boost::filesystem::ofstream binaryFileStream(binaryFilePath.c_str(), std::ios::binary);
    if (binaryFileStream.is_open()) {
        binaryFileStream << "Test";
        binaryFileStream.close();
    }

    Poco::Path aFile(binaryFilePath.c_str());
    boost::filesystem::ofstream archiveStream(testArchivePath.c_str(), std::ios::binary);
    Poco::Zip::Compress compress(archiveStream, true);
    compress.addFile(aFile, aFile);
    compress.close();
}

TEST_F(SoftwarePackageExtractorFixture, ArchiveDoesNotExist)
{
    EXPECT_FALSE(packageExtractor_->Extract("/usr/nonExistingArchive.zip", "/usr/nonExistingArchiveExtracted", id));
}

TEST_F(SoftwarePackageExtractorFixture, ExtractArchiveSuccess)
{
    EXPECT_CALL(fsMock_, ChangeFilePermissions(_, Eq(boost::filesystem::add_perms | boost::filesystem::owner_exe)))
        .WillRepeatedly(Return(true));
    EXPECT_TRUE(packageExtractor_->Extract(testArchivePath, testExtractionPath, id));

    EXPECT_CALL(fsMock_, DoesDirectoryExist(Eq(testExtractionPath))).WillOnce(Return(true));
    EXPECT_CALL(fsMock_, RemoveDirectory(Eq(testExtractionPath)));
    packageExtractor_->Cleanup(id);
}

}  // namespace libs
}  // namespace ucm
}  // namespace ara
