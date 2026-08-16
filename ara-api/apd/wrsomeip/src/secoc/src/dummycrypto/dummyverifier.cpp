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
/// @brief Adaptive Autosar API for Crypto Stack

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/

#include <crypto/crypt/dummyverifier.h>
#include <iostream>

namespace ara
{
namespace crypto
{
namespace crypt
{

/**
 * \brief Interface for verifying (i.e. digital signature or MAC).
 */
/**
 * \brief Destructor.
 */
DummyVerifier::~DummyVerifier()
{ }

/**
 * \brief Indicates start of processing of arbitrarily huge amounts of data in a streaming fashion.
 * \param parameters The parameters required to use the verifier. (e.g. nonce, IV, random)
 */
void DummyVerifier::Start(CipherParameters* parameters)
{ }

/**
 * \brief Processes chunk of work in a streaming fashion.
 * \param input The input data to be transformed by the verifier.
 */
void DummyVerifier::Update(const ara::crypto::Span<uint8_t>& input)
{
    std::lock_guard<std::mutex> guard(bufferLock);
    for (int i = 0; i < input.size(); i++) {
        bufferForProcessing.push_back(input[i]);
    }
}

/**
 * \brief Indicates finish of processing data in a streaming fashion.
 * \param authenticator The original authenticator to verify against.
 * \param length You may define a lesser length to be compared in case of MAC truncation for example.
 * \return True if the verification succeeded, false otherwise.
 */
bool DummyVerifier::Finish(const ara::crypto::Span<uint8_t>& authenticator, std::size_t length)
{
    bool result = false;

    uint8_t i, j, crc = 0;

    std::lock_guard<std::mutex> guard(bufferLock);
    for (i = 0; i < bufferForProcessing.size(); i++) {
        crc ^= bufferForProcessing[i];
        for (j = 0; j < tempKey.GetSize(); j++) {
            if (crc & 1)
                crc ^= (tempKey.GetKeyValue());
            crc >>= 1;
        }
    }
    if (authenticator[0] == crc) {
        result = true;
    }
    bufferForProcessing.clear();
    return result;
}

/**
 * \brief Single call method processing small amounts of data.
 * \param input The input data to be transformed by the verifier.
 * \param authenticator The original authenticator to verify against.
 * \param length You may define a lesser length to be compared in case of MAC truncation for example.
 * \return True if the verification succeeded, false otherwise.
 */
bool DummyVerifier::Process(const ara::crypto::Span<uint8_t>& input,
    const ara::crypto::Span<uint8_t>& authenticator,
    std::size_t length)
{
    return true;
}

}  // namespace crypt
}  // namespace crypto
}  // namespace ara
