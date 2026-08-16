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

/// @brief test cases for the simple file stream
struct BasicFileStreamTest : test::PerBaseTest
{
    BasicFileStreamTest()
        : folder_("test_folder/")
        , fileToRead_("test_folder/test_read")
        , fileToWrite_("test_folder/test_write")
        , contentToRead_("TestContent123")
    { }

protected:
    void SetUp() override
    {
        FileHelper::CreateFolder(folder_);
        FileHelper::WriteToFile(fileToRead_, contentToRead_);
    }

    void TearDown() override
    {
        FileHelper::DeleteFile(fileToRead_);
        FileHelper::DeleteFolder(folder_);
    }

    String folder_;
    String fileToRead_;
    String fileToWrite_;
    String contentToRead_;
};

TEST_F(BasicFileStreamTest, CreateCalledSuccessfully)
{
    auto res = BasicFileStream::Create(fileToRead_, std::ios_base::in);
    ASSERT_TRUE(res);
}

// DISABLED test
// TODO: move to file accessor tests
// TEST_F(BasicFileStreamTest, CreateCalledTwiceFillFail)
// {
// auto res = BasicFileStream::Create(fileToRead_, std::ios_base::in);
// ASSERT_TRUE(res);
//
// auto res2 = BasicFileStream::Create(fileToRead_, std::ios_base::in);
// ASSERT_FALSE(res2.HasValue());
// ASSERT_THAT(res2.Error(), Eq(PerErrc::kResourceBusy));
// }

// test that Create will succeed on second time if first stream is dead
TEST_F(BasicFileStreamTest, CreateCalledTwiceFillSuccessAFterDestructor)
{
    {
        auto res = BasicFileStream::Create(fileToRead_, std::ios_base::in);
        ASSERT_TRUE(res);
    }

    auto res2 = BasicFileStream::Create(fileToRead_, std::ios_base::in);
    ASSERT_TRUE(res2);
}

// read tests
TEST_F(BasicFileStreamTest, SimpleRead)
{
    auto res = BasicFileStream::Create(fileToRead_, std::ios_base::in);
    ASSERT_TRUE(res);

    auto stream = res.Value();
    ASSERT_TRUE(stream->good());

    String s;

    stream->read(s);
    ASSERT_THAT(s, contentToRead_);
}

// write tests
TEST_F(BasicFileStreamTest, SimpleWrite)
{
    {
        auto res = BasicFileStream::Create(fileToWrite_, std::ios_base::out);
        ASSERT_TRUE(res);

        auto stream = res.Value();

        stream->write(contentToRead_);
    }

    String s = FileHelper::ReadFromFile(fileToWrite_);
    ASSERT_THAT(s, contentToRead_);

    FileHelper::DeleteFile(fileToWrite_);
}

}  // namespace per
}  // namespace ara
