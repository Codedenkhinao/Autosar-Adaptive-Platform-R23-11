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

#include <sstream>
#include "test_environments.h"
#include "ara/iam/internal/grant/test/json_grant_helpers.h"

const std::string TestEnvironmentBase::kJsonFileSubPathGrants = "etc/access_control_list.json";
const std::string TestEnvironmentBase::kJsonFileSubPathProcess = "etc/MANIFEST.json";

TestEnvironment0::TestEnvironment0()
    :  // File/Folder structure
    rootApp0(root, "App0")
    , rootApp0Etc(rootApp0, "etc")
    , rootApp0EtcManifest(rootApp0Etc, "MANIFEST.json")
    , rootApp0EtcACL(rootApp0Etc, "access_control_list.json")

    // Process
    , rootApp0EtcManifestProcess("App0")

    // Grants
    , rootApp0EtcACLGrant(rootApp0EtcManifestProcess, ara::core::InstanceSpecifier("file0"))
{
    // Create the necessary manifest files containing the process information
    rootApp0EtcManifest.Write(ara::iam::internal::grant::test::GetProcessManifestContent(rootApp0EtcManifestProcess));

    // Create the necessary manifest files containing the grants information
    rootApp0EtcACL.Write(ara::iam::internal::grant::test::GetGrantManifestContent({rootApp0EtcACLGrant}));
}

TestEnvironment1::TestEnvironment1()
    :  // File/Folder structure
    rootApp1(root, "App1")
    , rootApp1Etc(rootApp1, "etc")
    , rootApp1EtcManifest(rootApp1Etc, "MANIFEST.json")
    , rootApp1EtcACL(rootApp1Etc, "access_control_list.json")

    // Process
    , rootApp1EtcManifestProcess("App1")

    // Grants
    , rootApp1EtcACLGrant1(rootApp1EtcManifestProcess, ara::core::InstanceSpecifier("file1"))
    , rootApp1EtcACLGrant2(rootApp1EtcManifestProcess, ara::core::InstanceSpecifier("file2"))
{
    // Create the necessary manifest files containing the process information
    rootApp1EtcManifest.Write(ara::iam::internal::grant::test::GetProcessManifestContent(rootApp1EtcManifestProcess));

    // Create the necessary manifest files containing the grants information
    rootApp1EtcACL.Write(
        ara::iam::internal::grant::test::GetGrantManifestContent({rootApp1EtcACLGrant1, rootApp1EtcACLGrant2}));
}

TestEnvironment2::TestEnvironment2()
    :  // File/Folder structure
    rootApp2(root, "App2")
    , rootApp2Etc(rootApp2, "etc")
    , rootApp2EtcACL(rootApp2Etc, "MANIFEST.json")

    // Grants
    , rootApp2EtcACLGrant(ara::exec::ProcessSpecifier(), ara::core::InstanceSpecifier("file2"))
{
    // Create the necessary manifest files containing the grants information
    rootApp2EtcACL.Write(ara::iam::internal::grant::test::GetGrantManifestContent({rootApp2EtcACLGrant}));
}

TestEnvironment3::TestEnvironment3()
    :  // File/Folder structure
    rootApp3(root, "App3")
{ }

TestEnvironment4::TestEnvironment4()
    :  // File/Folder structure
    rootApp4(root, "App4")
    , rootApp4Etc(rootApp4, "etc")
    , rootApp4EtcManifest(rootApp4Etc, "MANIFEST.json")
{
    // Create empty manifest
    rootApp4EtcManifest.Write("{}");
}
