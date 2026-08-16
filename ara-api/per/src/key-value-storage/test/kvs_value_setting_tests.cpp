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

#include "ara/per/key_value_storage.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/manifest_data.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/per_error_domain.h"
#include "ara/per/serializer.h"

#include "ara/per/test/file/file_helper.h"

#include "ara/core/instance_specifier.h"
#include "ara/core/vector.h"
#include "ara/core/string.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"
#include <boost/filesystem.hpp>

using ::testing::Eq;

struct StructType
{
    std::uint32_t integerField;
    ara::core::String stringField;

    using IsEnumerableTag = void;
    template <typename F>
    void enumerate(F& fun)
    {
        fun(this->integerField);
        fun(this->stringField);
    }
};

namespace ara
{
namespace per
{

struct KVSSerializationTests : test::PerBaseTest
{
    KVSSerializationTests()
        : test::PerBaseTest()
        , testData(ara::core::InstanceSpecifier("ara/port/simple"),
              false,
              "database",
              "test_folder/test_base",
              128,
              8192,
              0,
              "[{\"key\":\"key-bool\",\"value\":{\"bool\":true}},{\"key\":\"key-uint32\",\"value\":{\"uint32\":12345}"
              "}]",
              testFileInitData,
              false,
              false,
              0,
              0,
              "",
              "",
              "",
              "")
    { }

    void SetUp() override
    {

        manifest_.AccessInstance().AddData(testData);

        FileHelper::CreateFolder("test_folder/");
    }

    void TearDown() override
    {
        FileHelper::DeleteFolder("test_folder/");
    }

    void OpenTestStorage(SharedHandle<KeyValueStorage>& kvsHandle)
    {
        ASSERT_TRUE(FileHelper::PathExists(testData.uri_));
        auto kvs = ara::per::OpenKeyValueStorage(testData.specifier_);
        ASSERT_TRUE(kvs);

        kvsHandle = std::move(kvs).Value();
    }

protected:
    ara::core::Vector<FileInitData> testFileInitData{{"", ""}};
    ManifestData testData;
    DefaultTestManifest manifest_;
};

TEST_F(KVSSerializationTests, IntegerValue)
{
    ScopedFile database{testData.uri_};
    SharedHandle<KeyValueStorage> db{nullptr};

    OpenTestStorage(db);

    const std::uint32_t kIntegerValue{42};
    constexpr ara::core::StringView kIntegerKey{"IntegerKey"};

    ASSERT_TRUE(db->SetValue(kIntegerKey, kIntegerValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto integerResult = db->GetValue<std::uint32_t>(kIntegerKey);
    ASSERT_TRUE(integerResult) << integerResult.Error().Message().data();

    ASSERT_EQ(integerResult.Value(), kIntegerValue);
}

TEST_F(KVSSerializationTests, StringValue)
{
    ScopedFile database{testData.uri_};
    SharedHandle<KeyValueStorage> db{nullptr};

    OpenTestStorage(db);

    const ara::core::String kStringValue{"42"};
    constexpr ara::core::StringView kStringKey{"StringKey"};

    ASSERT_TRUE(db->SetValue(kStringKey, kStringValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto stringResult = db->GetValue<ara::core::String>(kStringKey);
    ASSERT_TRUE(stringResult) << stringResult.Error().Message().data();

    ASSERT_EQ(stringResult.Value(), kStringValue);
}

TEST_F(KVSSerializationTests, StructValue)
{
    ScopedFile database{testData.uri_};
    SharedHandle<KeyValueStorage> db{nullptr};

    OpenTestStorage(db);

    const StructType kStructValue{42, "42"};
    constexpr ara::core::StringView kStructKey{"StructKey"};

    ASSERT_TRUE(db->SetValue(kStructKey, kStructValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto structResult = db->GetValue<StructType>(kStructKey);
    ASSERT_TRUE(structResult) << structResult.Error().Message().data();

    ASSERT_EQ(structResult.Value().integerField, kStructValue.integerField);
    ASSERT_EQ(structResult.Value().stringField, kStructValue.stringField);
}

TEST_F(KVSSerializationTests, IntegerVectorValue)
{
    ScopedFile database{testData.uri_};
    SharedHandle<KeyValueStorage> db{nullptr};

    OpenTestStorage(db);

    using IntegerVector = ara::core::Vector<std::uint32_t>;

    const IntegerVector kIntegerVectorValue{42, 12};
    constexpr ara::core::StringView kIntegerVectorKey{"IntegerVectorKey"};

    ASSERT_TRUE(db->SetValue(kIntegerVectorKey, kIntegerVectorValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto integerVectorResult = db->GetValue<IntegerVector>(kIntegerVectorKey);
    ASSERT_TRUE(integerVectorResult) << integerVectorResult.Error().Message().data();

    ASSERT_EQ(integerVectorResult.Value(), kIntegerVectorValue);
}

TEST_F(KVSSerializationTests, StringVectorValue)
{
    ScopedFile database{testData.uri_};
    SharedHandle<KeyValueStorage> db{nullptr};

    OpenTestStorage(db);

    using StringVector = ara::core::Vector<ara::core::String>;

    const StringVector kStringVectorValue{"42", "12"};
    constexpr ara::core::StringView kStringVectorKey{"StringVectorKey"};

    ASSERT_TRUE(db->SetValue(kStringVectorKey, kStringVectorValue));
    ASSERT_TRUE(db->SyncToStorage());

    auto stringVectorResult = db->GetValue<StringVector>(kStringVectorKey);
    ASSERT_TRUE(stringVectorResult) << stringVectorResult.Error().Message().data();

    ASSERT_EQ(stringVectorResult.Value(), kStringVectorValue);
}

}  // namespace per
}  // namespace ara
