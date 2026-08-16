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

#ifndef ARA_EXEC_INTERNAL_TRUSTED_PLATFORM_H_
#define ARA_EXEC_INTERNAL_TRUSTED_PLATFORM_H_

#include "ara/core/string.h"

namespace ara
{
namespace exec
{
namespace internal
{

/// @brief An enum for the way how failed checks should be treated by EM.
enum LaunchBehavior
{
    kMonitoringMode,
    kStrictMode,
    kNoTrustedPlatformSupport
};

/// @brief Checks the authenticity of the platform, binaries, manifests and shared objects.
class TrustedPlatform final
{
public:
    /// @brief Constructor of an TrustedPlatform instance
    TrustedPlatform();

    /// @brief Deleted copy constructor, no copying foreseen.
    TrustedPlatform(const TrustedPlatform&) = delete;

    /// @brief Deleted copy assignment operator, no copying foreseen.
    TrustedPlatform& operator=(const TrustedPlatform&) = delete;

    /// @brief Move constructor.
    TrustedPlatform(TrustedPlatform&&) = default;

    /// @brief Move assignment operator.
    TrustedPlatform& operator=(TrustedPlatform&&) = default;

    /// @brief Destructor.
    ~TrustedPlatform() = default;

    /// @brief Returns the availabilty of the trust anchor on the platform.
    bool IsTrustAnchorAvailable();

    /// @brief Sets the way how failed checks should be treated.
    void SetExecutableLaunchBehavior(LaunchBehavior const behavior);

    /// @brief Checks if the trust anchor is available on the platform.
    bool CheckTrustAnchor();

    /// @brief Checks if the authenticity of the machine manifest can be established.
    bool CheckMachineManifest() const;

    /// @brief Checks if the authenticity of the execution manifest can be established.
    bool CheckExecutionManifest(const ara::core::String& executionManifestPath) const;

    /// @brief Checks if the authenticity of the application binary can be established.
    bool CheckExecutable(const ara::core::String& binaryPath) const;

    /// @brief Checks if the authenticity of the shared object can be established.
    bool CheckSharedObject(const ara::core::String& objectPath) const;

private:
    /// @brief Checks if the authenticity of the file can be established.
    bool CheckFile(const ara::core::String& filePath) const;

    /// @brief Checks if the trust anchor is available.
    bool CheckTrustAnchorAvailability() const;

    /// @brief The way how failed checks should be treated.
    LaunchBehavior behavior_;

    /// @brief A flag if the trust anchor is available
    bool trustedPlatformAvailable_;

    /// @brief A flag if the trusted platform was established.
    bool trustedPlatformEstablished_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_INTERNAL_TRUSTED_PLATFORM_H_
