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

#include <iostream>
#include <utility>

#include <ara/com/e2exf/transformer.h>
#include "ara/com/e2e/e2e_types.h"

#include "fault_injector.h"
#include "config_reader.h"

namespace ara
{

namespace com
{

namespace e2exf
{

const ara::com::e2e::Result Transformer::correctResult{com::e2e::SMState::kInit, com::e2e::ProfileCheckStatus::kOk};

Transformer::Transformer()
    : config{}
{
    std::cout << "vE2E Transformer not used\n";
}

Transformer::Transformer(Config&& cfg)
    : config{std::move(cfg)}
{ }

Transformer::Transformer(const ara::core::String& filePath, ConfigurationFormat configurationFormat)
    : config(std::move(LoadE2EConfiguration(filePath, configurationFormat)))
{ }

void Transformer::Protect(const DataIdentifier id, apd::crc::Buffer& buffer)
{
    const auto& protectorIt = config.profileProtectors.find(id);
    if (protectorIt == config.profileProtectors.end()) {
        throw std::invalid_argument{"Profile protector does not exist"};
    }

    auto protector = protectorIt->second;
    uint32_t profileHeaderLength{protector->GetHeaderLength()};
    uint32_t someipHeaderLength{protector->GetHeaderOffset()};
    if (buffer.size() < (someipHeaderLength + profileHeaderLength)) {
        throw std::out_of_range{"StdReturn::E_SAFETY_HARD_RUNTIMEERROR"};
    }
    protector->Protect(buffer);
}

ara::com::e2e::Result Transformer::Check(const DataIdentifier id, const apd::crc::Buffer& buffer)
{
    const auto& checkerIt = config.profileCheckers.find(id);
    const auto& stateMachineIt = config.stateMachines.find(id);
    if (checkerIt == config.profileCheckers.end() || stateMachineIt == config.stateMachines.end()) {
        throw std::invalid_argument{"Data identifier is invalid"};
    }

    const auto& checker = checkerIt->second;
    uint32_t profileHeaderLength{checker->GetHeaderLength()};
    uint32_t someipHeaderLength{checker->GetHeaderOffset()};
    if (buffer.size() < (someipHeaderLength + profileHeaderLength)) {
        throw std::out_of_range{"Data buffer is invalid"};
    }

    /// @uptrace{SWS_CM_90421, 5a2d433f143afe53a9a05075b5b22623abecf579}
    com::e2e::ProfileCheckStatus genericProfileCheckStatus;
    com::e2e::SMState smState;
    checker->Check(buffer, genericProfileCheckStatus);

    /// @uptrace{SWS_CM_90421, 5a2d433f143afe53a9a05075b5b22623abecf579}
    const auto& stateMachine = stateMachineIt->second;
    stateMachine->Check(genericProfileCheckStatus, smState);

    return ara::com::e2e::Result{smState, genericProfileCheckStatus};
}

void Transformer::ProtectOutOfPlace(const DataIdentifier id,
    const apd::crc::Buffer& inputBuffer,
    apd::crc::Buffer& outputBuffer)
{
    const auto& protectorIt = config.profileProtectors.find(id);
    if (protectorIt != config.profileProtectors.end()) {
#if defined(E2E_DEBUG)
        std::cout << "Sender: Transformer::protect." << std::endl;
#endif
        const auto& protector = protectorIt->second;
        uint32_t someipHeaderLength{protector->GetHeaderOffset()};
        if (inputBuffer.size() < someipHeaderLength) {
            throw std::out_of_range{"StdReturn::E_SAFETY_HARD_RUNTIMEERROR"};
        }

        uint32_t profileHeaderLength{protector->GetHeaderLength()};
        outputBuffer.resize(inputBuffer.size() + profileHeaderLength);
        std::copy(inputBuffer.begin(), inputBuffer.begin() + someipHeaderLength, outputBuffer.begin());
        std::copy(inputBuffer.begin() + someipHeaderLength,
            inputBuffer.end(),
            outputBuffer.begin() + someipHeaderLength + profileHeaderLength);
        protector->Protect(outputBuffer);
    } else {
#if defined(E2E_DEBUG)
        std::cerr << "Sender Transformer: no protection.\n";
#endif
        outputBuffer = inputBuffer;
    }
}

ara::com::e2e::Result Transformer::CheckOutOfPlace(const DataIdentifier id,
    const apd::crc::Buffer& inputBuffer,
    apd::crc::Buffer& outputBuffer)
{
    const auto& checkerIt = config.profileCheckers.find(id);
    const auto& stateMachineIt = config.stateMachines.find(id);
    if ((checkerIt == config.profileCheckers.end()) || stateMachineIt == config.stateMachines.end()) {
        std::cerr << "Receiver: Transformer: no protection.\n";
        outputBuffer = inputBuffer;
        return Transformer::correctResult;
    }

    const auto& checker = checkerIt->second;
    uint32_t profileHeaderLength{checker->GetHeaderLength()};
    uint32_t someipHeaderLength{checker->GetHeaderOffset()};
    std::size_t inputBufferLength = inputBuffer.size();

#if defined(E2E_DEVELOPMENT)
    lastValidBuffer.resize(inputBufferLength - profileHeaderLength);
    std::copy(inputBuffer.begin(), inputBuffer.begin() + someipHeaderLength, lastValidBuffer.begin());
    std::copy(inputBuffer.begin() + someipHeaderLength + profileHeaderLength,
        inputBuffer.end(),
        lastValidBuffer.begin() + someipHeaderLength);
    if (!FaultInjector::Corrupt(inputBuffer)) {
        return ara::com::e2e::Result{com::e2e::SMState::kInvalid, com::e2e::ProfileCheckStatus::kNoNewData};
    }
#endif

#if defined(E2E_DEBUG)
    std::cerr << "\nReceiver: Transformer::check.\n";
#endif

    if (inputBufferLength < (someipHeaderLength + profileHeaderLength)) {
        throw std::out_of_range{"StdReturn::E_SAFETY_HARD_RUNTIMEERROR"};
    }
    /// @uptrace{SWS_CM_90421, 5a2d433f143afe53a9a05075b5b22623abecf579}
    com::e2e::ProfileCheckStatus profileProfileCheckStatus;
    com::e2e::SMState smState;
    checker->Check(inputBuffer, profileProfileCheckStatus);

    const auto& stateMachine = stateMachineIt->second;
    stateMachine->Check(profileProfileCheckStatus, smState);

    /// @uptrace{SWS_CM_90421, 5a2d433f143afe53a9a05075b5b22623abecf579}
    outputBuffer.resize(inputBufferLength - profileHeaderLength);
    std::copy(inputBuffer.begin(), inputBuffer.begin() + someipHeaderLength, outputBuffer.begin());
    std::copy(inputBuffer.begin() + someipHeaderLength + profileHeaderLength,
        inputBuffer.end(),
        outputBuffer.begin() + someipHeaderLength);
    return ara::com::e2e::Result{smState, profileProfileCheckStatus};
}

bool Transformer::IsProtected(const DataIdentifier id) const
{
    return ((config.profileCheckers.find(id) != config.profileCheckers.end())
        || (config.stateMachines.find(id) != config.stateMachines.end()));
}
}  // namespace e2exf
}  // namespace com
}  // namespace ara
