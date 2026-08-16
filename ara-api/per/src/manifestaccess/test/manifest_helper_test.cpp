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

#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/test_helpers/test_manifests.h"
#include "ara/per/test_helpers/manifest_data.h"  // for ManifestData

#include "ara/per/test/file/file_helper.h"  // for file operations

#include "ara/core/vector.h"
#include "ara/core/string.h"
#include "ara/core/instance_specifier.h"

#include "ara/per/test/per_base_test.h"
#include "gmock/gmock.h"

using ara::core::String;
namespace mc = ara::per::manifest_constants;

constexpr auto kManifestFileName = "PER_MANIFEST.json";

namespace ara
{
namespace per
{

/// @brief Tests the ManifestHelper implementation
struct ManifestHelperTests : test::PerBaseTest
{
    void SetUp() override
    {
        ara::per::manifest_interface::OverrideManifestPath(kManifestFileName);
        auto result = CreateManifest();
        ASSERT_TRUE(result);

        referenceData_ = {
            ManifestData(ara::core::InstanceSpecifier("ara/port/RealDatabasePort"),
                false,
                "RealDatabase",
                "RealDatabase.json",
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
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/FakeDatabasePort"),
                false,
                "FakeDatabase",
                "/dummy/location/database2.json",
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
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/RedundantDatabase"),
                false,
                "RedundantDatabase",
                "Redundant.json",
                128,
                8192,
                0,
                "",
                testFileInitData,
                true,
                true,
                5,
                3,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray1"),
                false,
                "FileArray",
                "/opt/TestProcess/var/",
                128,
                8192,
                0,
                "",
                testFileInitData,
                true,
                true,
                5,
                3,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray2"),
                false,
                "FileArray2",
                "/opt/TestProcess/var/",
                128,
                8192,
                0,
                "",
                testFileInitData,
                true,
                false,
                6,
                2,
                "",
                "",
                "",
                ""),
            ManifestData(ara::core::InstanceSpecifier("ara/port/FileArray3"),
                true,
                "FileArray3",
                "/opt/TestProcess/var/",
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
                ""),
        };
    }

    void TearDown() override
    {
        for (auto& name : files_) {
            FileHelper::DeleteFile(name);
        }
        ara::per::manifest_interface::OverrideManifestPath("");
    }

protected:
    ara::core::Vector<ManifestData> referenceData_;
    ara::core::Vector<FileInitData> testFileInitData = {{"", ""}};

private:
    ara::core::Vector<String> files_;

    bool CreateFile(String const& path, String const& contents = "")
    {
        if (FileHelper::PathExists(path)) {
            return false;
        }

        FileHelper::WriteToFile(path, contents);
        files_.push_back(path);

        return true;
    }

    bool CreateManifest()
    {
        String manifest
            = "{ \
            \"persistency_port_prototype_to_key_value_database_mapping\" : \
            [ \
                { \
                    \"instance_specifier\" : \"ara/port/RealDatabasePort\", \
                    \"port_type\" : \"pr-port\", \
                    \"key_value_database\": \
                    { \
                        \"name\" : \"RealDatabase\", \
                        \"uri\" : \"RealDatabase.json\", \
                        \"redundancy_handlings\": \
                        { \
                            \"redundancy_m_out_of_n\": \
                            [ \
                            ], \
                            \"redundancy_crc\": \
                            [ \
                            ] \
                        } \
                    } \
                }, \
                { \
                    \"instance_specifier\" : \"ara/port/FakeDatabasePort\", \
                    \"port_type\" : \"pr-port\", \
                    \"key_value_database\": \
                    { \
                        \"name\" : \"FakeDatabase\", \
                        \"uri\" : \"/dummy/location/database2.json\", \
                        \"redundancy_handlings\": \
                        { \
                            \"redundancy_m_out_of_n\": \
                            [ \
                            ], \
                            \"redundancy_crc\": \
                            [ \
                            ] \
                        } \
                    } \
                }, \
                { \
                    \"instance_specifier\" : \"ara/port/RedundantDatabase\", \
                    \"port_type\" : \"provided-port\", \
                    \"key_value_database\": \
                    { \
                        \"name\" : \"RedundantDatabase\", \
                        \"uri\" : \"Redundant.json\", \
                        \"redundancy_handlings\": \
                        { \
                            \"redundancy_m_out_of_n\": \
                            [ \
                                { \
                                    \"M\": 3, \
                                    \"N\": 5 \
                                } \
                            ], \
                            \"redundancy_crc\": \
                            [ \
                                { \
                                    \"algorithm_family\": \"CRC32\", \
                                    \"length\": 32 \
                                } \
                            ] \
                        } \
                    } \
                } \
            ],  \
            \"persistency_port_prototype_to_file_array_mapping\" :  \
            [ \
				{ \
				  \"instance_specifier\" : \"ara/port/FileArray1\", \
				  \"port_type\" : \"pr-port\", \
				  \"file_array\": \
				  { \
					  \"name\" : \"FileArray\", \
					  \"uri\" : \"/opt/TestProcess/var/\", \
					  \"redundancy_handlings\": \
					  { \
						  \"redundancy_m_out_of_n\": \
						  [ \
							{ \
							  \"M\": 3, \
							  \"N\": 5 \
							} \
						  ], \
						  \"redundancy_crc\": \
						  [ \
							  { \
								  \"algorithm_family\": \"CRC32\", \
								  \"length\": 32 \
							  } \
						  ] \
					  } \
				  } \
				}, \
				{ \
				  \"instance_specifier\" : \"ara/port/FileArray2\", \
				  \"port_type\" : \"provided-port\", \
				  \"file_array\": \
				  { \
					  \"name\" : \"FileArray2\", \
					  \"uri\" : \"/opt/TestProcess/var/\", \
					  \"redundancy_handlings\": \
					  { \
						  \"redundancy_m_out_of_n\": \
						  [ \
							{ \
							  \"M\": 2, \
							  \"N\": 6 \
							} \
						  ], \
						  \"redundancy_crc\": \
						  [ \
						  ] \
					  } \
				  } \
				}, \
				{ \
				  \"instance_specifier\" : \"ara/port/FileArray3\", \
				  \"port_type\" : \"required-port\", \
				  \"file_array\": \
				  { \
					  \"name\" : \"FileArray3\", \
					  \"uri\" : \"/opt/TestProcess/var/\", \
					  \"redundancy_handlings\": \
					  { \
						  \"redundancy_m_out_of_n\": \
						  [ \
						  ], \
						  \"redundancy_crc\": \
						  [ \
						  ] \
					  } \
				  } \
				} \
            ] \
        }";

        return CreateFile(kManifestFileName, manifest);
    }
};

TEST_F(ManifestHelperTests, ResolveSymbolicNames)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(ManifestHelper::GetPortPath(record.specifier_).Value(), record.uri_);
    }
}

TEST_F(ManifestHelperTests, IsPortReadOnly)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(ManifestHelper::IsPortReadOnly(record.specifier_), record.isReadOnly_);
    }
}

TEST_F(ManifestHelperTests, ReadDatabaseEncryptionParams)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(ManifestHelper::GetCypherParameters(record.specifier_), record.cypherParameters_);
    }
}

TEST_F(ManifestHelperTests, GetRedundantCopiesCount)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(ManifestHelper::GetRedundantCopiesCount(record.specifier_), record.redundancyTotal_);
    }
}

TEST_F(ManifestHelperTests, UseCRCForPort)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(ManifestHelper::UseCRCForPort(record.specifier_), record.useCrc_);
    }
}

TEST_F(ManifestHelperTests, UseRedundantCopiesForPort)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(ManifestHelper::UseRedundantCopiesForPort(record.specifier_), record.useRedundancy_);
    }
}

TEST_F(ManifestHelperTests, GetMinimumNumberOfValidRedundantDatabases)
{
    for (const auto& record : referenceData_) {
        EXPECT_EQ(
            ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(record.specifier_), record.redundancyMinimal_);
    }
}

TEST_F(ManifestHelperTests, CheckParametersForNonExistingDatabase)
{
    ara::core::InstanceSpecifier kNonExistingDatabase("ThisDatabaseDoesNotExist");

    EXPECT_EQ(ManifestHelper::GetPortPath(kNonExistingDatabase).Error(), ara::per::PerErrc::kStorageNotFound);
    EXPECT_EQ(ManifestHelper::GetCypherParameters(kNonExistingDatabase), "");
    EXPECT_EQ(ManifestHelper::UseRedundantCopiesForPort(kNonExistingDatabase), false);
    EXPECT_EQ(ManifestHelper::UseCRCForPort(kNonExistingDatabase), false);
    EXPECT_EQ(ManifestHelper::GetRedundantCopiesCount(kNonExistingDatabase), 0u);
    EXPECT_EQ(ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(kNonExistingDatabase), 0u);
}

}  // namespace per
}  // namespace ara
