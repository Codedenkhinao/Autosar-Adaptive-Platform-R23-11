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
#include "parsing/version.h"

using ::testing::Eq;

namespace ara
{
namespace ucm
{
namespace libs
{

TEST(Version, CtorsTest)
{
    const Version vSimple{1, 2, 3};
    const Version vComplex{"3.3.3-beta+exp.sha.5114f85"};
    const ara::core::String vStr{"3.3.3-beta+exp.sha.5114f85"};

    ASSERT_EQ(vSimple.ToString().compare("1.2.3"), 0);
    ASSERT_EQ(vComplex.ToString().compare(vStr), 0);
    ASSERT_THROW(Version{"1.4a.5"}, std::invalid_argument);
}

TEST(Version, StrongRevisionLabelStringOperatorsTest)
{
    const Version refVersion = Version("3.3.3-beta+exp.sha.5114f85");
    const Version vEqualWithDifferentMetadata = Version("3.3.3-beta+exp.sha.0a80fce4");
    const Version vEqual = Version("3.3.3-beta+exp.sha.5114f85");
    const Version vMajorGreaterDifferentMetadata = Version("4.0.0-beta+exp.sha.0a80fce4");
    const Version vMajorLowerDifferentMetadata = Version("2.0.0-beta+exp.sha.0a80fce4");
    const Version vMinorGreaterDifferentMetadata = Version("3.4.0-beta+exp.sha.0a80fce4");
    const Version vMinorLowerDifferentMetadata = Version("3.2.0-beta+exp.sha.0a80fce4");
    const Version vPatchGreaterDifferentMetadata = Version("3.3.4-beta+exp.sha.0a80fce4");
    const Version vPatchLowerDifferentMetadata = Version("3.3.2-beta+exp.sha.0a80fce4");

    std::ostringstream versionStream;
    versionStream << refVersion;
    const ara::core::String versionStr = refVersion.ToString();

    EXPECT_TRUE(refVersion == vEqualWithDifferentMetadata);
    EXPECT_TRUE(refVersion == vEqual);
    EXPECT_TRUE(refVersion <= vEqual);
    EXPECT_TRUE(refVersion >= vEqual);
    EXPECT_TRUE(refVersion < vMajorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion <= vMajorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion > vMajorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion >= vMajorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion < vMinorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion <= vMinorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion > vMinorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion >= vMinorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion < vPatchGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion <= vPatchGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion > vPatchLowerDifferentMetadata);
    EXPECT_TRUE(refVersion >= vPatchLowerDifferentMetadata);
    ASSERT_EQ(versionStream.str().compare(versionStr.c_str()), 0);
}
TEST(Version, RevisionLabelStringOperatorsTest)
{
    const Version refVersion = Version("3.3.3_beta+exp.sha.5114f85");
    const Version vEqualWithDifferentMetadata = Version("3.3.3_beta+exp.sha.0a80fce4");
    const Version vEqual = Version("3.3.3_beta+exp.sha.5114f85");
    const Version vMajorGreaterDifferentMetadata = Version("4.0.0_beta+exp.sha.0a80fce4");
    const Version vMajorLowerDifferentMetadata = Version("2.0.0_beta+exp.sha.0a80fce4");
    const Version vMinorGreaterDifferentMetadata = Version("3.4.0_beta+exp.sha.0a80fce4");
    const Version vMinorLowerDifferentMetadata = Version("3.2.0_beta+exp.sha.0a80fce4");
    const Version vPatchGreaterDifferentMetadata = Version("3.3.4_beta+exp.sha.0a80fce4");
    const Version vPatchLowerDifferentMetadata = Version("3.3.2_beta+exp.sha.0a80fce4");

    std::ostringstream versionStream;
    versionStream << refVersion;
    const ara::core::String versionStr = refVersion.ToString();

    EXPECT_TRUE(refVersion == vEqualWithDifferentMetadata);
    EXPECT_TRUE(refVersion == vEqual);
    EXPECT_TRUE(refVersion <= vEqual);
    EXPECT_TRUE(refVersion >= vEqual);
    EXPECT_TRUE(refVersion < vMajorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion <= vMajorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion > vMajorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion >= vMajorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion < vMinorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion <= vMinorGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion > vMinorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion >= vMinorLowerDifferentMetadata);
    EXPECT_TRUE(refVersion < vPatchGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion <= vPatchGreaterDifferentMetadata);
    EXPECT_TRUE(refVersion > vPatchLowerDifferentMetadata);
    EXPECT_TRUE(refVersion >= vPatchLowerDifferentMetadata);
    ASSERT_EQ(versionStream.str().compare(versionStr.c_str()), 0);
}

}  // namespace libs
}  // namespace ucm
}  // namespace ara
