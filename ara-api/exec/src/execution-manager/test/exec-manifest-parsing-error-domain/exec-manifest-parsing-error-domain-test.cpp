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

#include "gtest/gtest.h"

#include "ara/exec/internal/manifest_parsing_error_domain.h"
#include "ara/core/string.h"

#include <utility>

using namespace ara::exec::internal;

/// Test that the ExecManifestParsingErrorDomain has the correct name.
/// Test that ExecManifestParsingErrorDomain can throw an exception from an error code.
TEST(ExecManifestParsingErrorDomain, ErrorDomainTest)
{
    ExecManifestParsingErrorDomain errorDomain{};

    ASSERT_EQ(errorDomain.Name(), "ExecManifestParsing");

    ASSERT_THROW(errorDomain.ThrowAsException(ExecManifestParsingErrc::kFunctionGroupNotInStateOff), std::exception);
}

/// Test that ExecManifestParsingErrorDomain emits the correct Message for a provided ErrorCode number.
TEST(ExecManifestParsingErrrorDomainTest, MessageTest)
{
    ExecManifestParsingErrorDomain errorDomain{};

    ASSERT_EQ(errorDomain.Message(static_cast<std::int32_t>(ExecManifestParsingErrc::kDirectoryStructureCorrupt)),
        "Directory structure invalid, no Executables found.");
    ASSERT_EQ(errorDomain.Message(static_cast<std::int32_t>(ExecManifestParsingErrc::kFunctionGroupNotInStateOff)),
        "FunctionGroup that shall be updated is not in State Off.");
    ASSERT_EQ(errorDomain.Message(static_cast<std::int32_t>(ExecManifestParsingErrc::kExecutableNotFound)),
        "The searched Executable was not found.");
    ASSERT_EQ(errorDomain.Message(static_cast<std::int32_t>(ExecManifestParsingErrc::kNotInitialized)),
        "The ExecutablesHandler instance was not properly initialized.");
    ASSERT_EQ(errorDomain.Message(static_cast<std::int32_t>(100)),
        "An unspecified error occured during Execution Manifest Parsing and Processing.");
}
