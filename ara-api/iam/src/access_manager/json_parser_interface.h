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
/// @brief Interface for the json parser

#ifndef ARA_IAM_INTERNAL_JSON_PARSER_INTERFACE_H_
#define ARA_IAM_INTERNAL_JSON_PARSER_INTERFACE_H_

#include <memory>
#include <vector>
#include "boost/filesystem.hpp"
#include "ara/core/result.h"
#include "ara/core/string.h"
#include "ara/iam/ifc/grant/grant.h"

namespace ara
{
namespace iam
{
namespace internal
{

/// @brief Interface for the parsing of json files
class JSONParserInterface
{
public:
    /// @brief Construct a new JSONParserInterface object
    JSONParserInterface() = default;

    /// @brief Destroy the JSONParserInterface object
    virtual ~JSONParserInterface() = default;

    /// @brief Parse manifest file
    ///
    /// @param manifestPath Path to the manifest
    /// @returns Vector containing pointers to grants or GrantSerializationErrc
    virtual ara::core::Result<std::vector<std::unique_ptr<ara::iam::ifc::grant::Grant>>> ParseGrants(
        const boost::filesystem::path& manifestPath)
        = 0;

    /// @brief Get the Process From manifest file
    ///
    /// @param manifestPath Path to the manifest
    /// @return Value of the entry process_name or nullopt if it could not be determined
    virtual ara::core::Optional<std::string> GetProcessFromManifest(const boost::filesystem::path& manifestPath) = 0;
};

}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_JSON_PARSER_INTERFACE_H_
