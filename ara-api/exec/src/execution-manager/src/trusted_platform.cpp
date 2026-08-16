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

#include "ara/exec/internal/trusted_platform.h"
#include "ara/exec/internal/logger.h"

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{

const char* const kCertExtension = ".pem";

ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger = ara::log::CreateLogger("EMTP", "TrustedPlatform", ara::exec::internal::kLogLevel);
    return logger;
}
}  // namespace

TrustedPlatform::TrustedPlatform()
    : behavior_(LaunchBehavior::kNoTrustedPlatformSupport)
    , trustedPlatformAvailable_(false)
    , trustedPlatformEstablished_(false)
{ }

bool TrustedPlatform::IsTrustAnchorAvailable()
{
    trustedPlatformAvailable_ = CheckTrustAnchorAvailability();
    return trustedPlatformAvailable_;
}

void TrustedPlatform::SetExecutableLaunchBehavior(LaunchBehavior const behavior)
{
    behavior_ = behavior;
}

bool TrustedPlatform::CheckTrustAnchor()
{
    if (!trustedPlatformAvailable_) {
        return false;
    }

    // TODO: check trust anchor and set trustedPlatformEstablished_
    return true;
}

bool TrustedPlatform::CheckMachineManifest() const
{
    // TODO: actually check manifest
    return true;
}

bool TrustedPlatform::CheckExecutionManifest(const ara::core::String& executionManifestPath) const
{
    return CheckFile(executionManifestPath);
}

bool TrustedPlatform::CheckExecutable(const ara::core::String& binaryPath) const
{
    return CheckFile(binaryPath);
}

bool TrustedPlatform::CheckSharedObject(const ara::core::String& objectPath) const
{
    return CheckFile(objectPath);
}

bool TrustedPlatform::CheckFile(const ara::core::String& filePath) const
{
    /// @uptrace{SWS_EM_02299, 079437a24d895f5e1a73919355e7745564071b6d}
    if (!trustedPlatformAvailable_) {
        GetLogger().LogDebug() << "Trust Anchor not available." << filePath << "will not be checked.";
        return true;
    }

    // TODO: actually check file and cert, and remove the dummy check that is always false.
    const ara::core::String certPath = filePath + kCertExtension;
    constexpr std::uint8_t kMaxSize = 3;
    bool checkPassed = certPath.size() < kMaxSize;

    if (!checkPassed && behavior_ == LaunchBehavior::kMonitoringMode) {
        GetLogger().LogWarn()
            << "The integrity and authenticity of" << filePath
            << "could not be establed. This is ignored because ExecutionManager is in Monitoring Mode.";
        checkPassed = true;
    }
    return checkPassed;
}

bool TrustedPlatform::CheckTrustAnchorAvailability() const
{
    // TODO: check if there is a certificate at a specific path available.
    return false;
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
