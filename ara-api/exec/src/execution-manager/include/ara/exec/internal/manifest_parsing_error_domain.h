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

#ifndef ARA_EXEC_INTERNAL_EXEC_MANIFEST_PARSING_ERROR_DOMAIN_H
#define ARA_EXEC_INTERNAL_EXEC_MANIFEST_PARSING_ERROR_DOMAIN_H

#include "ara/core/error_code.h"
#include "ara/core/exception.h"

namespace ara
{
namespace exec
{
namespace internal
{
enum class ExecManifestParsingErrc : ara::core::ErrorDomain::CodeType
{
    kDirectoryStructureCorrupt = 1,  ///< No valid Executables were found in the specified directory.
    kFunctionGroupNotInStateOff = 2,  ///< FunctionGroup to be updated is not in State Off.
    kExecutableNotFound = 3,  ///< Executable not found.
    kNotInitialized = 4,  ///< ExecutablesHandler is not properly configured.
};

class ExecManifestParsingException : public ara::core::Exception
{
public:
    explicit ExecManifestParsingException(ara::core::ErrorCode&& err)
        : ara::core::Exception(std::move(err))
    { }
};

class ExecManifestParsingErrorDomain final : public ara::core::ErrorDomain
{

    constexpr static ara::core::ErrorDomain::IdType kId
        = 0xc000000000000205ull;  ///< Error domain ID for ExecManifestParsingErrorDomain.

public:
    constexpr ExecManifestParsingErrorDomain() noexcept
        : ara::core::ErrorDomain(kId)
    { }

    const char* Name() const noexcept override
    {
        return "ExecManifestParsing";
    }

    const char* Message(ara::core::ErrorDomain::CodeType errorCode) const noexcept override
    {
        const ExecManifestParsingErrc code = static_cast<ExecManifestParsingErrc>(errorCode);
        switch (code) {
        case ExecManifestParsingErrc::kDirectoryStructureCorrupt:
            return "Directory structure invalid, no Executables found.";

        case ExecManifestParsingErrc::kFunctionGroupNotInStateOff:
            return "FunctionGroup that shall be updated is not in State Off.";

        case ExecManifestParsingErrc::kExecutableNotFound:
            return "The searched Executable was not found.";

        case ExecManifestParsingErrc::kNotInitialized:
            return "The ExecutablesHandler instance was not properly initialized.";

        default:
            return "An unspecified error occured during Execution Manifest Parsing and Processing.";
        }
    }

    void ThrowAsException(ara::core::ErrorCode const& errorCode) const noexcept(false) override
    {
        ara::core::ifc::ThrowOrTerminate<ExecManifestParsingException>(errorCode);
    }
};

namespace detail
{
constexpr ExecManifestParsingErrorDomain
    g_execManifestParsingErrorDomain;  ///< Static instance of ExecManifestParsingErrorDomain for MakeErrorCode
}

inline constexpr ara::core::ErrorDomain const& GetExecManifestParsingErrorDomain() noexcept
{
    return detail::g_execManifestParsingErrorDomain;
}

inline constexpr ara::core::ErrorCode MakeErrorCode(ExecManifestParsingErrc code,
    ara::core::ErrorDomain::SupportDataType data) noexcept
{
    return ara::core::ErrorCode(
        static_cast<ara::core::ErrorDomain::CodeType>(code), GetExecManifestParsingErrorDomain(), data);
}

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif
