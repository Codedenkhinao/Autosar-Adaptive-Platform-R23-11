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

/// @file
/// @brief This is a helper file to keep the code generating grants for testing purposes in a single file.

#ifndef ARA_IAM_INTERNAL_GRANT_TEST_JSON_GRANT_HELPERS_H_
#define ARA_IAM_INTERNAL_GRANT_TEST_JSON_GRANT_HELPERS_H_

#include <vector>
#include <string>
#include <sstream>
#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/exec/process_specifier.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace grant
{
namespace test
{

/// @brief Creates the gran json information (without any array)
///
/// @param grant grant
/// @return std::string
inline std::string GetGrantOnlyManifestContent(const ara::iam::ifc::grant::GrantDemoFC& grant)
{
    std::ostringstream stream;
    stream << "{" << std::endl;
    stream << "\"type\": \"GrantDemoFC\"," << std::endl;
    stream << "\"DemoFile\": \"" << grant.GetDemoFile().ToString() << "\"" << std::endl;
    stream << "}" << std::endl;
    return stream.str();
}

/// @brief Creates the content of a grant manifest file
///
/// @param grants Grants
/// @return Content of json. Note: Special chars, etc. are not considered
inline std::string GetGrantManifestContent(const std::vector<ara::iam::ifc::grant::GrantDemoFC>& grants)
{
    std::ostringstream stream;
    stream << "{" << std::endl;
    stream << "\"grants\": [" << std::endl;

    bool firstGrant = true;
    for (auto iter = grants.begin(); iter != grants.end(); ++iter) {
        if (!firstGrant) {
            stream << "," << std::endl;
        }

        // Grants do not contain a serialization routine as this may only be needed for testing purposes.
        // This special characters etc. are not considered. Futhermore a serialization using all members
        // of GrantDemoFC could pass if members are modified even though already existing json files will
        // not be working any longer. Therefore the string are hard coded.
        stream << GetGrantOnlyManifestContent(*iter);
        firstGrant = false;
    }
    stream << "]" << std::endl;
    stream << "}" << std::endl;
    return stream.str();
}

/// @brief Get the manifest containing the process
///
/// @param proc ProcessSpecifier
/// @return Content of json. Note: Special chars, etc. are not considered
inline std::string GetProcessManifestContent(const ara::exec::ProcessSpecifier& proc)
{
    std::ostringstream stream;
    stream << "{" << std::endl;
    stream << "\"process_name\": \"" << proc.ToString() << "\"" << std::endl;
    stream << "}" << std::endl;
    return stream.str();
}

}  // namespace test
}  // namespace grant
}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_GRANT_TEST_JSON_GRANT_HELPERS_H_
