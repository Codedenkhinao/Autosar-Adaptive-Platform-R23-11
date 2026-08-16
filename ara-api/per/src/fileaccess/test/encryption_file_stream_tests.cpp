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

#include "fileaccess/encrypted_file_stream_decorator.h"
#include "fileaccess/basic_file_stream.h"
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

/// @test cases for the encrypted file stream
struct EncryptedFileStreamTest : test::PerBaseTest
{
    EncryptedFileStreamTest()
        : folder_("test_folder/")
        , file_("test_folder/test_write")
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
    String file_;
};

TEST_F(EncryptedFileStreamTest, EncryptedFileWriteString)
{
    ScopedFile f(file_);
    String content = "TestContent123";
    String encryptedContent = "gVHGxLMGVMG123";

    auto streamRes = BasicFileStream::Create(file_, std::ios_base::out);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<EncryptedFileStreamDecorator>(stream, "");

    ASSERT_TRUE(stream->IsReady());

    stream->write(content);
    stream->flush();

    ASSERT_TRUE(FileHelper::PathExists(file_));

    auto targetContent = FileHelper::ReadFromFile(file_);
    ASSERT_THAT(targetContent, encryptedContent);
}

TEST_F(EncryptedFileStreamTest, EncryptedFileWriteByteArray)
{
    ScopedFile f(file_);
    String content = "TestContent123";
    String encryptedContent = "gVHGxLMGVMG123";

    auto streamRes = BasicFileStream::Create(file_, std::ios_base::out);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<EncryptedFileStreamDecorator>(stream, "");

    ASSERT_TRUE(stream->IsReady());

    stream->write(content.data(), content.size());
    stream->flush();

    ASSERT_TRUE(FileHelper::PathExists(file_));

    auto targetContent = FileHelper::ReadFromFile(file_);
    ASSERT_THAT(targetContent, encryptedContent);
}

TEST_F(EncryptedFileStreamTest, EncryptedFileReadTests)
{
    ScopedFile f(file_);
    String content = "TestContent123";
    String encryptedContent = "gVHGxLMGVMG123";

    FileHelper::WriteToFile(file_, encryptedContent);
    ASSERT_TRUE(FileHelper::PathExists(file_));

    auto streamRes = BasicFileStream::Create(file_, std::ios_base::in);
    if (!streamRes) {
        FAIL();
    }

    auto stream = streamRes.Value();
    stream = std::make_shared<EncryptedFileStreamDecorator>(stream, "");
    ASSERT_TRUE(stream->IsReady());

    EXPECT_THAT(stream->peek(), *content.data());
    EXPECT_THAT(stream->tell(), 0);
    EXPECT_THAT(stream->peek(), *content.data());

    {
        stream->seek(0);

        const std::size_t dataSize = 5;
        char data[dataSize];
        EXPECT_THAT(stream->read(data, dataSize), dataSize);

        String result(data, dataSize);
        EXPECT_THAT(result, Eq(content.substr(0, dataSize)));
    }

    {
        stream->seek(0);

        String result;
        stream->read(result);

        EXPECT_THAT(result, Eq(content));
    }

    {
        stream->clear();
        stream->seek(0);

        const std::size_t dataSize = 15;
        char data[dataSize];
        EXPECT_THAT(stream->getline(data, dataSize, '\n'), content.size());

        String result(data, dataSize - 1);
        EXPECT_THAT(result, Eq(content.substr(0, dataSize)));
    }
}

}  // namespace per
}  // namespace ara
