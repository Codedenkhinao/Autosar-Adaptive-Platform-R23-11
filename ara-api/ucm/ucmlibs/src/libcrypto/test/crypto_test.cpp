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

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "crypto/crypto.h"
#include "test-helpers/test_helper.h"

#include <botan/auto_rng.h>
#include <botan/base64.h>
#include <botan/ed25519.h>
#include <botan/pubkey.h>
#include <botan/hex.h>
#include <botan/x509_ca.h>
#include <botan/x509_ext.h>
#include <fstream>

using ::testing::DoAll;
using ::testing::Return;
using ::testing::SetArgReferee;
using ::testing::_;
using ::testing::Eq;
using ::testing::StrictMock;

namespace ara
{
namespace ucm
{
namespace libs
{

class CryptoTestFixture : public ::testing::Test
{

public:
    CryptoTestFixture()
    { }

    void SetUp() override
    {
        Botan::AutoSeeded_RNG rng;
        // Generate a random Ed25519 keypair
        std::unique_ptr<Botan::Private_Key> key = std::make_unique<Botan::Ed25519_PrivateKey>(rng);

        // Sign dummy
        Botan::PK_Signer signer(*key, rng, "SHA-256");
        signer.update(dummy_.c_str());
        const ara::core::Vector<uint8_t> signature = signer.signature(rng);

        // Encode signature with base64
        validSig_ = Botan::base64_encode(signature.data(), signature.size());

        // Create a certificate and assign it to validCrt_
        const std::chrono::time_point<std::chrono::system_clock> nowIn, laterIn;
        Botan::X509_Time now(nowIn), later(laterIn);
        validCrt_ = Botan::X509_CA::make_cert(
            &signer, rng, {"SHA-256", {}}, key->subject_public_key(), now, later, {}, {}, {})
                        .PEM_encode();
    }

    StrictMock<FilesystemMock> fsMock_;
    Crypto cr_{fsMock_};

    // Dummy
    const ara::core::String dummy_ = "test";
    const ara::core::String dummyFilePath_ = "test.txt";

    const ara::core::String validSigPath_ = "validSig.sig";
    const ara::core::String invalidSigPath_ = "invalidSig.sig";
    const ara::core::String invalidSigFormatPath_ = "invalidSigFormat.sig";

    // Signatures
    ara::core::String validSig_{};
    const ara::core::String invalidSig_
        = "iBqnw1HcgrMbBXjUCI4lKoA6WsmOQbp+M8chLfuNHGMiZvdQL6RSm2no3cl3Fm4jFTDhU/+44yAAvVHjLn0eDA==";
    const ara::core::String invalidSigFormat_
        = "iBqnw1HcgrMbBXjUCI4lKoA6WsmOQbp+M8chLfuNHGMiZvdQL6RSm2no3cl3Fm4jFTDhU/"
          "+44yAAvVHjLn0eDQiBqnw1HcgrMbBXjUCI4lKoA6WsmOQbp+M8chLfuNHGMiZvdQL6RSm2no3cl3Fm4jFTDhU/+44yAAvVHjLn0eDQ==";

    // Certificates
    ara::core::String validCrt_{};
    const ara::core::String invalidCrtFormat_
        = "-----BEGIN "
          "CERTIFICATE-----MIIBmTCCAUugAwhvz+"
          "vUlwVTb1LwDmisc1wwBQYDK2VwMDYxFTATBgNVBAMTDEFQRC1QQUNLQUdFUjELMAkGA1UEBhMCWloxEDAOBgNVBAoTB0FVVE9TQVIwHhcNMj"
          "ExMjE3MTQzNjA1WhcNMzExMjE1MTQzNjA1WjA2MRUwEwYDVQQDEwxBUEQtUEFDS0FHRVIxCzAJBgNVBAYTAlpaMRAwDgYDVQQKEwdBVVRPU0"
          "FSMCowBQYDK2VwAyEAGnjVVlPxyyM7bsic8FhwQQzupb3zYMcmoBmKvAixhqqjbjBsMCEGA1UdDgQaBBhJIaT3yWe1OLYIniS3qey1EHAPu0"
          "tzWd8wDgYDVR0PAQH/BAQDAgEGMBIGA1UdEwEB/"
          "wQIMAYBAf8CAQEwIwYDVR0jBBwwGoAYSSGk98lntTi2CJ4kt6nstRBwD7tLc1nfMAUGAytlcANBAJxOAoZ5z7zyke+"
          "armHUworTI5JLTj0qFOFb8Vns2rNlm5OfT6QjbeifZJd/"
          "x3NoN6rxiJyEOqjbrydtfGXZBwwMIIBmTCCAUugAwhvz+"
          "vUlwVTb1LwDmisc1wwBQYDK2VwMDYxFTATBgNVBAMTDEFQRC1QQUNLQUdFUjELMAkGA1UEBhMCWloxEDAOBgNVBAoTB0FVVE9TQVIwHhcNMj"
          "ExMjE3MTQzNjA1WhcNMzExMjE1MTQzNjA1WjA2MRUwEwYDVQQDEwxBUEQtUEFDS0FHRVIxCzAJBgNVBAYTAlpaMRAwDgYDVQQKEwdBVVRPU0"
          "FSMCowBQYDK2VwAyEAGnjVVlPxyyM7bsic8FhwQQzupb3zYMcmoBmKvAixhqqjbjBsMCEGA1UdDgQaBBhJIaT3yWe1OLYIniS3qey1EHAPu0"
          "tzWd8wDgYDVR0PAQH/BAQDAgEGMBIGA1UdEwEB/"
          "wQIMAYBAf8CAQEwIwYDVR0jBBwwGoAYSSGk98lntTi2CJ4kt6nstRBwD7tLc1nfMAUGAytlcANBAJxOAoZ5z7zyke+"
          "armHUworTI5JLTj0qFOFb8Vns2rNlm5OfT6QjbeifZJd/x3NoN6rxiJyEOqjbrydtfGXZBww=-----END CERTIFICATE-----";
};

TEST_F(CryptoTestFixture, VerifyMessage_ValidSignature)
{
    EXPECT_CALL(fsMock_, ReadFromFile(Eq(validSigPath_), _)).WillOnce(DoAll(SetArgReferee<1>(validSig_), Return(true)));
    EXPECT_CALL(fsMock_, ReadFromFile(Eq(dummyFilePath_), _)).WillOnce(DoAll(SetArgReferee<1>(dummy_), Return(true)));
    EXPECT_TRUE(cr_.VerifyMessage(validCrt_, dummyFilePath_, validSigPath_));
}

TEST_F(CryptoTestFixture, VerifyMessage_InvalidSignature)
{
    EXPECT_CALL(fsMock_, ReadFromFile(Eq(invalidSigPath_), _))
        .WillOnce(DoAll(SetArgReferee<1>(invalidSig_), Return(true)));
    EXPECT_CALL(fsMock_, ReadFromFile(Eq(dummyFilePath_), _)).WillOnce(DoAll(SetArgReferee<1>(dummy_), Return(true)));
    EXPECT_FALSE(cr_.VerifyMessage(validCrt_, dummyFilePath_, invalidSigPath_));
}

TEST_F(CryptoTestFixture, VerifyMessage_InvalidSignatureFormat)
{
    EXPECT_CALL(fsMock_, ReadFromFile(Eq(invalidSigFormatPath_), _))
        .WillOnce(DoAll(SetArgReferee<1>(invalidSigFormat_), Return(true)));
    EXPECT_FALSE(cr_.VerifyMessage(validCrt_, dummyFilePath_, invalidSigFormatPath_));
}

TEST_F(CryptoTestFixture, VerifyMessage_InvalidCrtFormat)
{
    EXPECT_FALSE(cr_.VerifyMessage(invalidCrtFormat_, dummyFilePath_, validSigPath_));
}

TEST_F(CryptoTestFixture, GetFileHash_Valid)
{
    EXPECT_CALL(fsMock_, ReadFromFile(Eq(dummyFilePath_), _))
        .WillOnce(DoAll(SetArgReferee<1>(validSig_), Return(true)));
    ASSERT_FALSE(cr_.GetFileHash(dummyFilePath_).empty());
}

}  // namespace libs
}  //  namespace ucm
}  //  namespace ara
