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

#include "ara/per/kvsparser/json_parser.h"
#include "ara/per/test/file/file_helper.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/kvstype/kvs_type.h"
#include "ara/per/per_error_domain.h"

#include "ara/core/vector.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

using ::testing::Eq;
using ::testing::SizeIs;
using ara::per::kvstype::KvsType;

namespace ara
{
namespace per
{
namespace kvsparser
{

struct JsonParserTest : test::PerBaseTest
{
    JsonParserTest()
        : folder_("test_folder/")
    { }

protected:
    void SetUp() override
    {
        plainFile_ = ManifestData(ara::core::InstanceSpecifier("ara/port/RealDatabasePort"),
            false,
            "database",
            "test_folder/database.json",
            128,
            8192,
            0,
            "",
            testFileInitData,
            false,
            false,
            0,
            0,
            "",
            "",
            "",
            "");

        crcFile_ = ManifestData(ara::core::InstanceSpecifier("ara/port/CrcPort"),
            false,
            "database_crc",
            "test_folder/database_crc.json",
            128,
            8192,
            0,
            "",
            testFileInitData,
            false,
            true,
            0,
            0,
            "",
            "",
            "",
            "");

        readOnlyFile_ = ManifestData(ara::core::InstanceSpecifier("ara/port/ReadOnlyPort"),
            true,
            "database_read_only",
            "test_folder/database_read_only.json",
            128,
            8192,
            0,
            "",
            testFileInitData,
            false,
            false,
            0,
            0,
            "",
            "",
            "",
            "");

        manifest_.AccessInstance().AddData(plainFile_);
        manifest_.AccessInstance().AddData(crcFile_);
        manifest_.AccessInstance().AddData(readOnlyFile_);

        FileHelper::CreateFolder(folder_);
    }

    void TearDown() override
    {

        FileHelper::DeleteFolder(folder_);
    }

    ManifestData plainFile_;
    ManifestData crcFile_;
    ManifestData readOnlyFile_;
    DefaultTestManifest manifest_;
    ara::core::String folder_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};
};

TEST_F(JsonParserTest, ParseKvsJsonSuccessPlainFile)
{
    ara::core::String json
        = "["
          "   {"
          "       \"key\": \"platform_application\","
          "       \"value\": {"
          "           \"bool\": true"
          "       },"
          "       \"checksum\": 1639441683"
          "   }"
          "]";

    ScopedFile f(plainFile_.uri_);
    FileHelper::WriteToFile(plainFile_.uri_, json);

    ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_TRUE(parseRes);
    auto data = std::move(parseRes).Value();

    ASSERT_THAT(data.size(), 1);
    ASSERT_THAT(data.front().GetKey(), Eq("platform_application"));
    ASSERT_THAT(data.front().GetBool(), Eq(true));
}

TEST_F(JsonParserTest, ParseKvsJsonSuccessArrayFile)
{
    ara::core::String json
        = "["
          "   {"
          "       \"key\": \"uint8array\","
          "       \"value\": {"
          "           \"sint8[]\": [2,4,254]"
          "       },"
          "       \"checksum\": 3612473348"
          "   }"
          "]";

    ScopedFile f(plainFile_.uri_);
    FileHelper::WriteToFile(plainFile_.uri_, json);

    ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_TRUE(parseRes);
    auto data = std::move(parseRes).Value();

    ASSERT_THAT(data.size(), 1);
    ASSERT_THAT(data.front().GetKey(), Eq("uint8array"));

    auto getRes = data.front().GetArray<std::int8_t>();
    ASSERT_TRUE(getRes);

    ara::core::Vector<std::int8_t> expected{2, 4, static_cast<std::int8_t>(254)};
    ara::core::Vector<std::int8_t> actual = std::move(getRes).Value();
    EXPECT_EQ(expected, actual);
}

TEST_F(JsonParserTest, ParseKvsJsonSuccessObjectFile)
{
    ara::core::String json
        = "["
          "   {"
          "       \"key\": \"outer\","
          "       \"value\": {"
          "           \"object[]\": ["
          "               {"
          "                   \"key\": \"inner_int\","
          "                   \"value\": {"
          "                       \"sint16\": 10"
          "                   },"
          "                   \"checksum\": 3612473348"
          "               },"
          "               {"
          "                   \"key\": \"inner_bool\","
          "                   \"value\": {"
          "                       \"bool\": true"
          "                   },"
          "                   \"checksum\": 3612473348"
          "               },"
          "               {"
          "                   \"key\": \"inner_array\","
          "                   \"value\": {"
          "                       \"uint16[]\": [10,800]"
          "                   },"
          "                   \"checksum\": 3612473348"
          "               }"
          "           ]"
          "       },"
          "       \"checksum\": 3612473348"
          "   }"
          "]";

    ScopedFile f(plainFile_.uri_);
    FileHelper::WriteToFile(plainFile_.uri_, json);

    ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_TRUE(parseRes);
    auto data = std::move(parseRes).Value();

    ASSERT_THAT(data.size(), 1);
    KvsType complex = data.front();
    ASSERT_THAT(complex.GetKey(), Eq("outer"));

    auto getKvsArrayRes = complex.GetArray<KvsType>();
    ASSERT_TRUE(getKvsArrayRes);
    auto kvsArray = std::move(getKvsArrayRes).Value();

    ASSERT_THAT(kvsArray.size(), 3);
    ASSERT_THAT(kvsArray[0].GetKey(), Eq("inner_int"));
    ASSERT_THAT(kvsArray[0].GetSInt(), 10);
    ASSERT_THAT(kvsArray[1].GetKey(), Eq("inner_bool"));
    ASSERT_THAT(kvsArray[1].GetBool(), true);
    ASSERT_THAT(kvsArray[2].GetKey(), Eq("inner_array"));

    auto getArrayRes = kvsArray[2].GetArray<std::uint16_t>();
    ASSERT_TRUE(getArrayRes);

    ara::core::Vector<std::uint16_t> expected{10, 800};
    ara::core::Vector<std::uint16_t> actual = std::move(getArrayRes).Value();
    EXPECT_EQ(expected, actual);
}

TEST_F(JsonParserTest, ParseKvsJsonFailsInCaseOfNoFile)
{
    ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_FALSE(parseRes);
    ASSERT_THAT(parseRes.Error(), Eq(ara::per::PerErrc::kFileNotFound));
}

TEST_F(JsonParserTest, ParseKvsJsonFailsInCaseOfBadJson)
{
    {
        ara::core::String json
            = "["
              "   {"
              "       key\": \"uint8array\","
              "       \"value\": {"
              "           \"sint8[]\": [2,4,254]"
              "       },"
              "       \"checksum\": 3612473348"
              "   }"
              "]";

        ScopedFile f(plainFile_.uri_);
        FileHelper::WriteToFile(plainFile_.uri_, json);

        ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

        auto parseRes = kvsparser::parseKvsJson(managed);
        EXPECT_FALSE(parseRes);
        EXPECT_THAT(parseRes.Error(), Eq(ara::per::PerErrc::kIntegrityCorrupted));
    }

    {
        ara::core::String json
            = "["
              "   {"
              "       \"key\": \"uint8array\","
              "       \"value\": {"
              "           \"sint8[]\": [2,4,254]"
              "       },"
              "       \"checksum\": 3612473348"
              "]";

        ScopedFile f(plainFile_.uri_);
        FileHelper::WriteToFile(plainFile_.uri_, json);

        ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

        auto parseRes = kvsparser::parseKvsJson(managed);
        EXPECT_FALSE(parseRes);
        EXPECT_THAT(parseRes.Error(), Eq(ara::per::PerErrc::kIntegrityCorrupted));
    }

    {
        ara::core::String json
            = "["
              "   {"
              "       \"key\": \"uint8array\","
              "       \"value\": {"
              "           \"sint8[]\": [2,4,254]"
              "       }"
              "       \"checksum\": 3612473348"
              "   }"
              "]";

        ScopedFile f(plainFile_.uri_);
        FileHelper::WriteToFile(plainFile_.uri_, json);

        ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

        auto parseRes = kvsparser::parseKvsJson(managed);
        EXPECT_FALSE(parseRes);
        EXPECT_THAT(parseRes.Error(), Eq(ara::per::PerErrc::kIntegrityCorrupted));
    }
}

TEST_F(JsonParserTest, ParseKvsJsonSuccessPlainCrcFile)
{
    ara::core::String json
        = "["
          "   {"
          "       \"key\": \"hello-key-add-value\","
          "       \"value\": {"
          "           \"sint32\": 2"
          "       },"
          "       \"checksum\": 3612473348"
          "   },"
          "   {"
          "       \"key\": \"db_checksum\","
          "       \"value\": {"
          "           \"uint32\": 2065477008"
          "       }"
          "   }"
          "]";

    ManagedFile managed(crcFile_.specifier_, crcFile_.uri_);

    {
        auto accessor = managed.GetOutputStream();
        ASSERT_TRUE(accessor);
        accessor.Value()->WriteText(json);
    }

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_TRUE(parseRes);
    auto data = std::move(parseRes).Value();

    ASSERT_THAT(data, SizeIs(1));
    ASSERT_THAT(data.front().GetKey(), Eq("hello-key-add-value"));
    ASSERT_THAT(data.front().GetSInt(), 2);
}

TEST_F(JsonParserTest, ParseKvsJsonSkipsIndividualBadCrc)
{
    ara::core::String json
        = "["
          "   {"
          "       \"key\": \"hello-key-add-value\","
          "       \"value\": {"
          "           \"sint32\": 2"
          "       },"
          "       \"checksum\": 3612473388"
          "   },"
          "   {"
          "       \"key\": \"db_checksum\","
          "       \"value\": {"
          "           \"uint32\": 2065477008"
          "       }"
          "   }"
          "]";

    ManagedFile managed(crcFile_.specifier_, crcFile_.uri_);

    {
        auto accessor = managed.GetOutputStream();
        ASSERT_TRUE(accessor);
        accessor.Value()->WriteText(json);
    }

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_TRUE(parseRes);
}

TEST_F(JsonParserTest, ParseKvsJsonFailsInCaseOfBadDBChecksum)
{
    ara::core::String json
        = "["
          "   {"
          "       \"key\": \"hello-key-add-value\","
          "       \"value\": {"
          "           \"sint32\": 2"
          "       }"
          "   },"
          "   {"
          "       \"key\": \"db_checksum\","
          "       \"value\": {"
          "           \"uint32\": 2000000008"
          "       }"
          "   }"
          "]";

    ScopedFile f(crcFile_.uri_);
    FileHelper::WriteToFile(crcFile_.uri_, json);

    ManagedFile managed(crcFile_.specifier_, crcFile_.uri_);

    auto parseRes = kvsparser::parseKvsJson(managed);
    ASSERT_FALSE(parseRes);
    ASSERT_THAT(parseRes.Error(), Eq(ara::per::PerErrc::kIntegrityCorrupted));
}

TEST_F(JsonParserTest, WriteKvsJsonSuccessForSimpleCase)
{
    ScopedFile f(plainFile_.uri_);
    ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

    kvs_items_t items;
    KvsType item(true);
    item.SetKey("k");
    items.push_back(item);

    auto writeRes = writeKvsJson(items, managed);
    ASSERT_TRUE(writeRes);

    ara::core::String actualData = FileHelper::ReadFromFile(plainFile_.uri_);
    ara::core::String expectedData
        = "[{"
          "\"key\":\"k\","
          "\"value\":{"
          "\"bool\":true"
          "}}]";

    ASSERT_THAT(expectedData, Eq(actualData));
}

TEST_F(JsonParserTest, WriteKvsJsonSuccessForComplexObjectFile)
{
    ScopedFile f(plainFile_.uri_);
    ManagedFile managed(plainFile_.specifier_, plainFile_.uri_);

    KvsType item;
    item.SetKey("m");

    KvsType subInteger(1);
    subInteger.SetKey("si");

    KvsType subObject;
    subObject.SetKey("so");

    KvsType subsubInteger(2);
    subsubInteger.SetKey("ssi");

    EXPECT_TRUE(subObject.AddArrayItem(subsubInteger));
    EXPECT_TRUE(item.AddArrayItem(subInteger));
    EXPECT_TRUE(item.AddArrayItem(subObject));

    kvs_items_t items;
    items.push_back(item);

    auto writeRes = writeKvsJson(items, managed);
    ASSERT_TRUE(writeRes);

    ara::core::String actualData = FileHelper::ReadFromFile(plainFile_.uri_);
    ara::core::String expectedData
        = "[{"
          "\"key\":\"m\","
          "\"value\":{"
          "\"object[]\":["
          "{"
          "\"key\":\"si\","
          "\"value\":{"
          "\"sint32\":1"
          "}"
          "},"
          "{"
          "\"key\":\"so\","
          "\"value\":{"
          "\"object[]\":["
          "{"
          "\"key\":\"ssi\","
          "\"value\":{"
          "\"sint32\":2"
          "}}]}}]}}]";

    ASSERT_THAT(expectedData, Eq(actualData));
}

TEST_F(JsonParserTest, WriteKvsJsonSuccessForCrcCase)
{
    ScopedFile f(crcFile_.uri_);
    ManagedFile managed(crcFile_.specifier_, crcFile_.uri_);

    kvs_items_t items;
    KvsType item(true);
    item.SetKey("k");
    items.push_back(item);

    auto writeRes = writeKvsJson(items, managed);
    ASSERT_TRUE(writeRes);

    ara::core::String actualData = FileHelper::ReadFromFile(crcFile_.uri_);
    ara::core::String expectedData
        = "[{"
          "\"key\":\"k\","
          "\"value\":{"
          "\"bool\":true"
          "},"
          "\"checksum\":37236298"
          "},"
          "{"
          "\"key\":\"db_checksum\","
          "\"value\":{"
          "\"uint32\":37236298"
          "},"
          "\"checksum\":1491061057"
          "}]";

    ASSERT_THAT(expectedData, Eq(actualData));
}

TEST_F(JsonParserTest, WriteKvsJsonFailsForReadOnlyFile)
{
    ManagedFile managed(readOnlyFile_.specifier_, readOnlyFile_.uri_);

    kvs_items_t items;
    KvsType item(true);
    item.SetKey("k");
    items.push_back(item);

    auto writeRes = writeKvsJson(items, managed);
    ASSERT_FALSE(writeRes);
    ASSERT_THAT(writeRes.Error(), Eq(ara::per::PerErrc::kIllegalWriteAccess));
}

}  // namespace kvsparser
}  // namespace per
}  // namespace ara
