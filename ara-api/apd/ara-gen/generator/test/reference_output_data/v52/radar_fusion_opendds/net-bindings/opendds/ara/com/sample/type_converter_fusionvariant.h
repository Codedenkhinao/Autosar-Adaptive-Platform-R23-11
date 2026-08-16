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

#ifndef ARA_COM_SAMPLE_TYPE_CONVERTER_FUSIONVARIANT_H_
#define ARA_COM_SAMPLE_TYPE_CONVERTER_FUSIONVARIANT_H_

#include <cassert>

#include "ara/com/types.h"
#include "ara/com/internal/dds_idl/dds_idl_types_binding.h"

// Header generated from ARXML
#include "ara/com/sample/impl_type_fusionvariant.h"

// Headers generated from IDL
#include "ara/com/sample/impl_type_fusionvariantTypeSupportS.h"
#include "ara/com/sample/impl_type_fusionvariantTypeSupportImpl.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
inline ::dds_types::ara::com::sample::FusionVariant ConvertToIdl(::ara::com::sample::FusionVariant const& source)
{
    switch (source) {
    case ::ara::com::sample::FusionVariant::FV_CHINA:
        return ::dds_types::ara::com::sample::FV_CHINA;
    case ::ara::com::sample::FusionVariant::FV_RUSSIA:
        return ::dds_types::ara::com::sample::FV_RUSSIA;
    default:
        assert(false);
    }
}

inline ::ara::com::sample::FusionVariant ConvertFromIdl(::dds_types::ara::com::sample::FusionVariant const& source)
{
    switch (source) {
    case ::dds_types::ara::com::sample::FV_CHINA:
        return ::ara::com::sample::FusionVariant::FV_CHINA;
    case ::dds_types::ara::com::sample::FV_RUSSIA:
        return ::ara::com::sample::FusionVariant::FV_RUSSIA;
    default:
        assert(false);
    }
}

}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SAMPLE_TYPE_CONVERTER_FUSIONVARIANT_H_
