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

/// @file Wrapper structs to create a testing environment with the needed files

#ifndef ARA_IAM_INTERNAL_TEST_TESTENVIRONMENTS_H
#define ARA_IAM_INTERNAL_TEST_TESTENVIRONMENTS_H

#include "wrapper_file.h"
#include "wrapper_folder.h"
#include "wrapper_temp_folder.h"
#include "ara/exec/process_specifier.h"
#include "ara/iam/ifc/grant/grant_demo_fc.h"

// The test environment is split into three structs
// * TestEnvironment0
// * TestEnvironment1
// * TestEnvironment2
// * TestEnvironment3
// representing the folder structures for App1 to App3.
// The can be intitiated seperately or a new TestEnvironment can
// virtually inherit from multiple bases classes.
//
// If all are combined the created a file structure in a temp folder (root) as follows:
//
// root
//    + App0
//         +- etc
//              +- MANIFEST.json
//              +- access_control_list.json
//    + App1
//         +- etc
//              +- MANIFEST.json
//              +- access_control_list.json
//    + App2
//         +- etc
//              +- access_control_list.json
//    + App3
//    + App4
//         +- etc
//              +- MANIFEST.json
//
//
// App2 does not contain a MANIFEST.json and App3 does not contain any
// data at all.
//
// The ProcessSpecifier specified in the manifest files are
//   * rootApp0EtcManifestProcess
//   * rootApp1EtcManifestProcess
// and the grants
//   * rootApp0EtcACLGrant
//   * rootApp1EtcACLGrant
//   * rootApp2EtcACLGrant
// For rootApp2EtcACLGrant a dummy process specifier is used, since the process information
// has intentially not been added to the MANIFEST.json. Thus this grant cannot be added.
//
// The manifest files contain the needed json data in order to be parsed.

/// @brief Base class for test environments
///
struct TestEnvironmentBase
{
    static const std::string
        kJsonFileSubPathGrants;  ///< relative path to the manifest containing the grant information
    static const std::string
        kJsonFileSubPathProcess;  ///< relative path to the manifest containing the process information

    const WrapperTempFolder root;  ///< root folder

    /// @brief Construct a new Test Environment Base object
    ///
    TestEnvironmentBase() = default;

    /// @brief Destroy the Test Environment Base object
    ///
    virtual ~TestEnvironmentBase() = default;
};

/// @brief TestEnvironment for App0 (one grant)
///
struct TestEnvironment0 : public virtual TestEnvironmentBase
{
    // Folder Structure
    // root
    //    + App0
    //         +- etc
    //              +- MANIFEST.json
    //              +- access_control_list.json

    const WrapperFolder rootApp0;  ///< app folder
    const WrapperFolder rootApp0Etc;  ///< app folder
    const WrapperFile rootApp0EtcManifest;  ///< application manifest
    const WrapperFile rootApp0EtcACL;  ///< grant manifest

    // Process informations
    const ara::exec::ProcessSpecifier rootApp0EtcManifestProcess;  ///< Process

    // Grant information
    const ara::iam::ifc::grant::GrantDemoFC rootApp0EtcACLGrant;  ///< Grant

    /// @brief Construct a new Test Environment
    ///
    TestEnvironment0();
};

/// @brief TestEnvironment for App2 (two grants)
///
struct TestEnvironment1 : public virtual TestEnvironmentBase
{
    // Folder Structure
    // root
    //    + App1
    //         +- etc
    //              +- MANIFEST.json
    //              +- access_control_list.json
    const WrapperFolder rootApp1;  ///< app folder
    const WrapperFolder rootApp1Etc;  ///< etc folder
    const WrapperFile rootApp1EtcManifest;  ///< application manifest
    const WrapperFile rootApp1EtcACL;  ///< grant manifest

    // Process informations
    const ara::exec::ProcessSpecifier rootApp1EtcManifestProcess;  ///< Process

    // Grant information
    const ara::iam::ifc::grant::GrantDemoFC rootApp1EtcACLGrant1;  ///< Grant
    const ara::iam::ifc::grant::GrantDemoFC rootApp1EtcACLGrant2;  ///< Grant

    /// @brief Construct a new Test Environment
    ///
    TestEnvironment1();
};

/// @brief TestEnvironment for App2 (one unusable grant without process)
///
struct TestEnvironment2 : public virtual TestEnvironmentBase
{
    // Folder Structure
    // root
    //    + App2
    //         +- etc
    //              +- access_control_list.json
    const WrapperFolder rootApp2;  ///< app folder
    const WrapperFolder rootApp2Etc;  ///< etc folder
    const WrapperFile rootApp2EtcACL;  ///< grant manifest

    // Note: App2 has no process information.
    const ara::iam::ifc::grant::GrantDemoFC rootApp2EtcACLGrant;  ///< Grant

    /// @brief Construct a new Test Environment
    ///
    TestEnvironment2();
};

/// @brief TestEnvironment for App3 (empty folder)
///
struct TestEnvironment3 : public virtual TestEnvironmentBase
{
    // Folder Structure
    // root
    //    + App3
    const WrapperFolder rootApp3;  ///< app folder

    /// @brief Construct a new Test Environment
    ///
    TestEnvironment3();
};

/// @brief TestEnvironment for App3 (empty process manifest)
///
struct TestEnvironment4 : public virtual TestEnvironmentBase
{
    // Folder Structure
    // root
    //    + App4
    //         +- etc
    //              +- MANIFEST.json (empty manifest)
    const WrapperFolder rootApp4;  ///< app folder
    const WrapperFolder rootApp4Etc;  ///< etc folder
    const WrapperFile rootApp4EtcManifest;  ///< application manifest

    /// @brief Construct a new Test Environment
    ///
    TestEnvironment4();
};

/// @brief Combination of TestEnvironment0, TestEnvironment1, TestEnvironment2, TestEnvironment3, TestEnvironment4
///
struct TestEnvironmentComplete
    : public TestEnvironment0
    , public TestEnvironment1
    , public TestEnvironment2
    , public TestEnvironment3
    , public TestEnvironment4
{
    /// @brief Construct a new Test Environment
    ///
    TestEnvironmentComplete() = default;
};

#endif  // ARA_IAM_INTERNAL_TEST_TESTENVIRONMENTS_H
