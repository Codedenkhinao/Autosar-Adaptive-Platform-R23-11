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

#ifndef ARA_COM_SAMPLE_RADAR_COMMON_H_
#define ARA_COM_SAMPLE_RADAR_COMMON_H_

/// @uptrace{SWS_CM_01012, 02511b5804aa1ae58e6504f6d7f54e46ee275c57}
/// @file radar_common.h

#include <string.h>
#include "ara/core/array.h"

/// @uptrace{SWS_CM_01001, 9a5b793536c19f3ba315d8b10945e6c88c171589}
#include "ara/com/types.h"

#include "ara/com/exception.h"
#include "ara/core/error_code.h"
/// @uptrace{SWS_CM_10372, 1b3350aa89ed8cdbc01326258b0c86e4f7cd7103}
#include "ara/com/sample/impl_type_fusionvariant.h"
#include "ara/com/sample/impl_type_position.h"
#include "ara/com/sample/impl_type_radarobjects.h"
#include "impl_type_string.h"
#include <cstdint>
#include "error_domain_specificerrors.h"
#include "error_domain_ucmerrordomain.h"
/// @uptrace{SWS_CM_01005, 4a0e6c911288843796534a5afaedbc29f8e2d60a}
namespace ara
{
namespace com
{
namespace sample
{

class radar
{
public:
    static constexpr ara::com::internal::ServiceId service_id = 0x52be;
    static constexpr ara::com::internal::ServiceVersion service_version_major = 0x1;
    static constexpr ara::com::internal::ServiceVersion service_version_minor = 0x0;
    static constexpr ara::core::Array<ara::core::ErrorCode, 0> Adjust_PossibleErrors = {};

    struct AdjustOutput
    {
        bool success;
        ::ara::com::sample::Position effective_position;

        using IsEnumerableTag = void;
        template <typename F>
        void enumerate(F& fun)
        {
            fun(success);
            fun(effective_position);
        }
    };
    static constexpr ara::core::Array<ara::core::ErrorCode, 2> Calibrate_PossibleErrors = {
        ::ara::ucm::pkgmgr::MakeErrorCode(::ara::ucm::pkgmgr::UCMErrorDomainErrc::kAuthenticationFailed, 0),
        ::ara::com::sample::MakeErrorCode(::ara::com::sample::SpecificErrorsErrc::kInvalidConfigString, 0),
    };

    struct CalibrateOutput
    {
        bool result;

        using IsEnumerableTag = void;
        template <typename F>
        void enumerate(F& fun)
        {
            fun(result);
        }
    };
    static constexpr ara::core::Array<ara::core::ErrorCode, 0> FireAndForget_PossibleErrors = {};

};

}  // namespace sample
}  // namespace com
}  // namespace ara
#endif  // ARA_COM_SAMPLE_RADAR_COMMON_H_
