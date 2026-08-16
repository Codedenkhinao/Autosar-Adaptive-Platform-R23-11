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

#include "fileaccess/crc_file_stream_decorator.h"
#include "fileaccess/basic_file_stream.h"
#include "fileaccess/checksum_calculator.h"
#include "ara/per/per_error_domain.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/core/string.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

#include <fstream>
#include <string>

using ara::core::String;
using ::testing::Eq;

namespace ara
{
namespace per
{

/// @brief test cases for the simple file stream
struct CrcFileStreamTest : test::PerBaseTest
{
    CrcFileStreamTest()
        : folder_("test_folder/")
        , fileToRead_("test_folder/test_read")
        , fileToWrite_("test_folder/test_write")
    { }

protected:
    void SetUp() override
    {
        FileHelper::CreateFolder(folder_);
    }

    void TearDown() override
    {
        FileHelper::DeleteFolder(folder_);
    }

    String folder_;
    String fileToRead_;
    String fileToWrite_;
};

TEST_F(CrcFileStreamTest, CrcFileCreationSuccess)
{
    ScopedFile f(fileToWrite_);
    String crcFile = fileToWrite_ + ".crc";
    String expectedCrc = "663832784";
    String content = "TestContent123";

    auto streamRes = BasicFileStream::Create(fileToWrite_, std::ios_base::out);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<CrcFileStreamDecorator>(stream, crcFile);

    ASSERT_TRUE(stream->IsReady());

    stream->write(content);
    stream->flush();

    ASSERT_TRUE(FileHelper::PathExists(fileToWrite_));
    ASSERT_TRUE(FileHelper::PathExists(crcFile));

    auto targetContent = FileHelper::ReadFromFile(fileToWrite_);
    auto crcContent = FileHelper::ReadFromFile(crcFile);

    ASSERT_THAT(targetContent, content);
    ASSERT_THAT(crcContent, expectedCrc);

    FileHelper::DeleteFile(crcFile);
}

TEST_F(CrcFileStreamTest, CrcCalculationIsCorrect)
{
    ScopedFile f(fileToWrite_);
    String crcFile = fileToWrite_ + ".crc";
    String content = "TestContent123";

    auto streamRes = BasicFileStream::Create(fileToWrite_, std::ios_base::out);
    if (!streamRes) {
        FAIL();
    }
    auto stream = std::make_shared<CrcFileStreamDecorator>(streamRes.Value(), crcFile);

    ASSERT_TRUE(stream->IsReady());
    stream->write(content);
    stream->flush();

    auto crcContent = FileHelper::ReadFromFile(crcFile);
    auto calculatedCrcRes = utils::CalculateCRCForFile(fileToWrite_);
    if (!calculatedCrcRes) {
        FAIL();
    }

    ASSERT_THAT(std::stoi(crcContent.c_str()), calculatedCrcRes.Value());

    FileHelper::DeleteFile(crcFile);
}

TEST_F(CrcFileStreamTest, StreamRewriteCrcFileAfterEachFlush)
{
    ScopedFile f(fileToWrite_);
    String crcFile = fileToWrite_ + ".crc";
    String expectedCrc = "663832784";
    String secondExpectedCrc = "1018853966";
    String content = "TestContent123";

    auto streamRes = BasicFileStream::Create(fileToWrite_, std::ios_base::out);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<CrcFileStreamDecorator>(stream, crcFile);
    ASSERT_TRUE(stream->IsReady());

    stream->write(content);
    stream->flush();

    auto targetContent = FileHelper::ReadFromFile(fileToWrite_);
    auto crcContent = FileHelper::ReadFromFile(crcFile);

    ASSERT_THAT(targetContent, content);
    ASSERT_THAT(crcContent, expectedCrc);

    // write again, check that crc file will change too
    stream->write(content);
    stream->flush();

    targetContent = FileHelper::ReadFromFile(fileToWrite_);
    crcContent = FileHelper::ReadFromFile(crcFile);

    ASSERT_THAT(targetContent, content + content);
    ASSERT_THAT(crcContent, secondExpectedCrc);

    FileHelper::DeleteFile(crcFile);
}

TEST_F(CrcFileStreamTest, CrcCheckWillFailInCaseOfNoFile)
{
    String crcFile = fileToWrite_ + ".crc";
    FileHelper::WriteToFile(crcFile, "Content");

    auto streamRes = BasicFileStream::Create(fileToWrite_, std::ios_base::out);
    if (!streamRes) {
        FAIL();
    }
    auto stream = streamRes.Value();

    FileHelper::DeleteFile(fileToWrite_);

    stream = std::make_shared<CrcFileStreamDecorator>(stream, crcFile);
    auto readyRes = stream->IsReady();
    ASSERT_FALSE(readyRes);
    ASSERT_THAT(readyRes.Error(), PerErrc::kPhysicalStorageFailure);

    FileHelper::DeleteFile(crcFile);
}

TEST_F(CrcFileStreamTest, CrcCheckWillFailInCaseOfNoCrcFile)
{
    String crcFile = fileToWrite_ + ".crc";
    FileHelper::WriteToFile(fileToWrite_, "Content");

    auto streamRes = BasicFileStream::Create(fileToWrite_, std::ios_base::in);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<CrcFileStreamDecorator>(stream, crcFile);
    auto readyRes = stream->IsReady();
    ASSERT_FALSE(readyRes);
    ASSERT_THAT(readyRes.Error(), PerErrc::kIntegrityCorrupted);

    FileHelper::DeleteFile(fileToWrite_);
}

TEST_F(CrcFileStreamTest, CrcCheckWillFailInCaseOfWrongCrc)
{
    String crcFile = fileToWrite_ + ".crc";
    FileHelper::WriteToFile(fileToWrite_, "Content");
    FileHelper::WriteToFile(crcFile, "12");

    auto streamRes = BasicFileStream::Create(fileToWrite_, std::ios_base::in);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<CrcFileStreamDecorator>(stream, crcFile);
    auto readyRes = stream->IsReady();
    ASSERT_FALSE(readyRes);
    ASSERT_THAT(readyRes.Error(), PerErrc::kIntegrityCorrupted);

    FileHelper::DeleteFile(fileToWrite_);
}

}  // namespace per
}  // namespace ara
