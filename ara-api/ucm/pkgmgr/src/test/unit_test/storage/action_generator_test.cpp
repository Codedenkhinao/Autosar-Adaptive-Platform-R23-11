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

#include "parsing/software_package.h"
#include "parsing/software_package_manifest.h"

#include "parsing/software_cluster_manifest.h"
#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_cluster.h"

#include "storage/action_generator.h"
#include "storage/install_action.h"
#include "storage/remove_action.h"
#include "storage/reversible_action.h"
#include "storage/update_action.h"

#include "test_helper.h"
#include "extraction/filesystem.h"

#include "ara/core/string.h"
#include "ara/core/map.h"

#include <array>
#include <cstdint>
#include <fstream>
#include <typeinfo>

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

using String = ara::core::String;
using namespace std::string_literals;

class ActionGeneratorTestFixture : public testing::TestWithParam<ara::core::Array<ActionType, 3>>
{
public:
    libs::FilesystemMock fs_;  // may be used by others, should be created (one of) first
    ara::log::Logger& log_{ara::log::CreateLogger("AGTF",
        "Test",
        ara::log::LogLevel::kVerbose)};  // may be used by others, should be created (one of) first

    const ara::core::String destination_path_ = "/destination_path";

    SoftwareClusterManifest swclManifest_{""s,
        ""s,
        ""s,
        libs::Version("0.5.0"),
        "swclA",
        ""s,
        ""s,
        ""s,
        libs::Version("1.0.0"),
        ""s,
        {""s},
        {""s},
        {},
        ""s};
};

TEST_P(ActionGeneratorTestFixture, CreateActions)
{
    ara::core::Map<ara::core::String, ara::core::String> files;

    ara::core::Map<ActionType, std::unique_ptr<ReversibleAction>> sampleActions;

    std::unique_ptr<SoftwarePackageManifest> m1 = createSwpManifest(ActionType::kInstall, "", files, "SWCL_D");
    std::unique_ptr<SoftwarePackageManifest> m2 = createSwpManifest(ActionType::kRemove, "", files, "SWCL_D");
    std::unique_ptr<SoftwarePackageManifest> m3 = createSwpManifest(ActionType::kUpdate, "", files, "SWCL_D");

    GetHistoryType s1{0, ""s, ""s, ActionType::kInstall, ResultType::kVerificationFailed, 0};
    GetHistoryType s2{0, ""s, ""s, ActionType::kRemove, ResultType::kVerificationFailed, 0};
    GetHistoryType s3{0, ""s, ""s, ActionType::kUpdate, ResultType::kVerificationFailed, 0};

    EXPECT_CALL(fs_, DoesFileExist({"/new_"})).Times(4).WillRepeatedly(Return(true));

    sampleActions[ActionType::kInstall] = std::make_unique<InstallAction>(fs_,
        "",
        "",
        *m1,
        s1,
        ara::core::StringView(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    sampleActions[ActionType::kRemove] = std::make_unique<RemoveAction>(fs_,
        "",
        "",
        *m2,
        s2,
        ara::core::StringView(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());
    sampleActions[ActionType::kUpdate] = std::make_unique<UpdateAction>(fs_,
        "",
        "",
        *m3,
        s3,
        ara::core::StringView(""),
        0,
        ara::core::String(""),
        log_,
        std::make_unique<JsonHelperMock>());

    std::unique_ptr<SoftwarePackageManifest> referenceManifest = createSwpManifest(GetParam()[0], "", files, "SWCL_D");

    std::unique_ptr<ReversibleAction> referenceAction = ActionGenerator()(fs_,
        destination_path_,
        ""s,
        *referenceManifest,
        GetHistoryType{0,
            swclManifest_.shortName_,
            swclManifest_.version_.ToString(),
            referenceManifest->actionType_,
            ResultType::kActivated,
            0},
        0,
        ""s,
        log_);

    ASSERT_EQ(typeid(*referenceAction).name(), typeid(*sampleActions[GetParam()[0]]).name());
    ASSERT_NE(typeid(*referenceAction).name(), typeid(*sampleActions[GetParam()[1]]).name());
    ASSERT_NE(typeid(*referenceAction).name(), typeid(*sampleActions[GetParam()[2]]).name());

    ASSERT_EQ(referenceAction->finalDestinationPath_,
        destination_path_ + "/" + swclManifest_.shortName_ + "/" + swclManifest_.version_.ToString());
    ASSERT_EQ(referenceAction->extractionPath_, ""s);

    ASSERT_EQ(referenceAction->manifest_.actionType_, sampleActions[GetParam()[0]]->manifest_.actionType_);
    ASSERT_EQ(referenceAction->snapshot_.Action, sampleActions[GetParam()[0]]->snapshot_.Action);
}

INSTANTIATE_TEST_CASE_P(ActionGeneratorTests,
    ActionGeneratorTestFixture,
    testing::Values(  //
        ara::core::Array<ActionType, 3>{ActionType::kInstall, ActionType::kRemove, ActionType::kUpdate},
        ara::core::Array<ActionType, 3>{ActionType::kRemove, ActionType::kInstall, ActionType::kUpdate},
        ara::core::Array<ActionType, 3>{ActionType::kUpdate, ActionType::kInstall, ActionType::kRemove}  //
        ));

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
