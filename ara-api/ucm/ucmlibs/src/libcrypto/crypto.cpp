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

#include "crypto/crypto.h"

#include "ara/core/array.h"
#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "extraction/filesystem.h"

#include <botan/pubkey.h>
#include <botan/x509_key.h>
#include <botan/x509cert.h>
#include <botan/base64.h>
#include <botan/hash.h>
#include <botan/hex.h>
#include <fstream>
#include <botan/tls_session_manager.h>
#include <botan/x509path.h>

namespace ara
{
namespace ucm
{
namespace libs
{

Crypto::Crypto(const libs::Filesystem& fs) noexcept
    : fs_{fs}
{ }

Crypto::~Crypto() = default;

bool Crypto::CheckSignature(const ara::core::String& certificate,
    const ara::core::String& signature,
    std::vector<std::uint8_t>& message) const noexcept
{
    try {
        Botan::X509_Certificate cert(reinterpret_cast<const uint8_t*>(certificate.c_str()), certificate.size());
        // Get the public key from the certificate
        std::unique_ptr<Botan::Public_Key> public_key(cert.subject_public_key());
        const Botan::secure_vector<uint8_t> signature_val = Botan::base64_decode(signature.c_str());
        Botan::PK_Verifier verifier(*public_key, "SHA-256");
        verifier.update(message);

        if (verifier.check_signature(signature_val)) {
            return true;
        }
    } catch (Botan::Exception& e) {
    }
    return false;
}

bool Crypto::VerifyMessage(const ara::core::String& certificate,
    const ara::core::String& filePath,
    const ara::core::String& signaturePath) const noexcept
{
    try {
        // Create a X509_Certificate object from certificate
        Botan::X509_Certificate cert(reinterpret_cast<const uint8_t*>(certificate.c_str()), certificate.size());

        // Get the public key from the certificate
        std::unique_ptr<Botan::Public_Key> key(cert.subject_public_key());

        // Load signature
        ara::core::String signatureString{};
        if (!fs_.ReadFromFile(signaturePath, signatureString) || signatureString.empty()) {
            return false;
        }

        constexpr size_t signatureMaxLength = 89;
        if (signatureString.length() > signatureMaxLength) {
            return false;
        }

        constexpr size_t base64DecodeMaxOutput = 69;
        ara::core::Array<uint8_t, base64DecodeMaxOutput> signatureBuf;

        // Decode signature
        const size_t signatureBufLength = Botan::base64_decode(signatureBuf.data(), signatureString.data());

        // Check signature
        Botan::PK_Verifier verifier(*key, "SHA-256");

        // Load file
        ara::core::String fileBuf;
        if (!fs_.ReadFromFile(filePath, fileBuf) || fileBuf.empty()) {
            return false;
        }

        ara::core::Vector<uint8_t> bytes;
        std::transform(std::begin(fileBuf), std::end(fileBuf), std::back_inserter(bytes), [](char c) { return c; });

        if (!verifier.verify_message(bytes.data(), bytes.size(), signatureBuf.data(), signatureBufLength)) {
            // Not valid
            return false;
        }
    } catch (Botan::Exception& e) {
        return false;
    }

    return true;
}

bool Crypto::VerifyCertChain(ara::core::Vector<ara::core::String>& certificates) const noexcept
{
    Botan::Path_Validation_Restrictions restrictions;
    Botan::Certificate_Store_In_Memory trusted;

    ara::core::String subjectCert = certificates[0];
    Botan::X509_Certificate x509SubjectCert(reinterpret_cast<const uint8_t*>(subjectCert.data()), subjectCert.size());

    for (uint16_t index = 1; index < certificates.size(); index++) {
        Botan::X509_Certificate x509_cert{
            reinterpret_cast<const uint8_t*>(certificates[index].c_str()), certificates[index].size()};
        trusted.add_certificate(x509_cert);
    }
    trusted.add_certificate(Botan::X509_Certificate(kRootCert_));
    return Botan::x509_path_validate(x509SubjectCert, restrictions, trusted).successful_validation();
}

ara::core::String Crypto::GetFileHash(const ara::core::String& filePath) const noexcept
{
    ara::core::String stringBuf{};
    if (!fs_.ReadFromFile(filePath, stringBuf)) {
        return ara::core::String{};
    }

    std::unique_ptr<Botan::HashFunction> cal(Botan::HashFunction::create("SHA-256"));

    ara::core::Vector<uint8_t> bytes{};
    std::transform(std::begin(stringBuf), std::end(stringBuf), std::back_inserter(bytes), [](char c) { return c; });

    if (bytes.size() > 0) {
        cal->update(bytes.data(), bytes.size());
    }

    return ara::core::String(Botan::hex_encode(cal->final()));
}

}  //  namespace libs
}  //  namespace ucm
}  //  namespace ara
