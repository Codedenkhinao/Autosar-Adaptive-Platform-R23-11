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

#include "grant_query_client_impl_fake.h"

namespace ara
{
namespace iam
{
namespace internal
{
namespace grantqueryclient
{

const IAMGrantQueryClientImplFake::myGrantType IAMGrantQueryClientImplFake::myHasGrant(
    ara::exec::ProcessSpecifier("proc0"),
    ara::core::InstanceSpecifier("file0"));

const IAMGrantQueryClientImplFake::myGrantType IAMGrantQueryClientImplFake::myHasNotGrant(
    ara::exec::ProcessSpecifier("proc1"),
    ara::core::InstanceSpecifier("file1"));

const IAMGrantQueryClientImplFake::myGrantType IAMGrantQueryClientImplFake::myErrorGrant(
    ara::exec::ProcessSpecifier("proc2"),
    ara::core::InstanceSpecifier("file2"));

ara::core::Result<bool> IAMGrantQueryClientImplFake::HasGrant(const ara::iam::ifc::grant::Grant& grant)
{
    if (grant.IsEqual(myHasGrant)) {
        return true;
    } else if (grant.IsEqual(myHasNotGrant)) {
        return false;
    } else {
        return ara::core::Result<bool>::FromError(ara::iam::ifc::grantqueryclient::GrantQueryClientErrc::kError);
    }
}

}  // namespace grantqueryclient
}  // namespace internal
}  // namespace iam
}  // namespace ara
