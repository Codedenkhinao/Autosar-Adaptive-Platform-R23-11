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

/// @file Fake grant query client for testing

#ifndef ARA_IAM_INTERNAL_GRANTQUERYCLIENT_TEST_MOCK_GRANT_QUERY_CLIENT_FAKE_H_
#define ARA_IAM_INTERNAL_GRANTQUERYCLIENT_TEST_MOCK_GRANT_QUERY_CLIENT_FAKE_H_

#include "ara/iam/ifc/grant/grant_demo_fc.h"
#include "ara/iam/ifc/grantqueryclient/grant_query_client_interface.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace grantqueryclient
{

class IAMGrantQueryClientImplFake : public ara::iam::ifc::grantqueryclient::IAMGrantQueryClientInterface
{
public:
    using myGrantType = ara::iam::ifc::grant::GrantDemoFC;

    static const myGrantType myHasGrant;
    static const myGrantType myHasNotGrant;
    static const myGrantType myErrorGrant;

    /// @brief Construct a new IAMGrantQueryClientImplFake object
    IAMGrantQueryClientImplFake(void) = default;

    /// @brief Destroy the IAMGrantQueryClientImplFake object
    virtual ~IAMGrantQueryClientImplFake() override = default;

    /// @brief Checks if the given grant exists
    ///
    /// @param grant Grant
    /// @returns ara::core::Result<bool> true, if access has been granted. false if the access is forbidden.
    ///                                 In case of an error the appropriate error code GrantQueryClientErrc
    ///                                 is returend
    virtual ara::core::Result<bool> HasGrant(const ara::iam::ifc::grant::Grant& grant) override;
};

}  // namespace grantqueryclient
}  // namespace internal
}  // namespace iam
}  // namespace ara

#endif  // ARA_IAM_INTERNAL_GRANTQUERYCLIENT_TEST_MOCK_GRANT_QUERY_CLIENT_FAKE_H_
