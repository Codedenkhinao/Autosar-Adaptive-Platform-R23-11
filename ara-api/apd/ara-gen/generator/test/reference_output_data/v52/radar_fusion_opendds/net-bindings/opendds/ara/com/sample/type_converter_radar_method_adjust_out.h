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

#ifndef ARA_COM_SAMPLE_TYPE_CONVERTER_RADAR_METHOD_ADJUST_OUT_H_
#define ARA_COM_SAMPLE_TYPE_CONVERTER_RADAR_METHOD_ADJUST_OUT_H_

#include "ara/com/types.h"
#include "ara/com/internal/dds_idl/dds_idl_types_binding.h"


// Headers generated from IDL
#include "ara/com/sample/impl_type_radar_method_adjust_outTypeSupportS.h"
#include "ara/com/sample/impl_type_radar_method_adjust_outTypeSupportImpl.h"

// Type converter headers
#include "ara/com/sample/type_converter_position.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{
/// @uptrace{SWS_CM_11042, 8cbbd1e2fb51189a8f50d9dab367d2993b37adf3}
/// @uptrace{SWS_CM_11043, 9596835605390901dfdee8dccbcaa6ebe8b992e1}
/// @uptrace{SWS_CM_11044, 0138c14fcba7c7f943b7ece1780264b38ce3bf8e}
/// @uptrace{SWS_CM_11046, 404b8ef2a6d3dbd12793b906fdf667dec8fd7560}
/// @uptrace{SWS_CM_11047, 025d32085ca80ea4d6ad65ce4521c31deb7138d5}
/// @uptrace{SWS_CM_11048, e5ca234acd657cbb1c9767af3189033e7237016b}
/// @uptrace{SWS_CM_11049, a55e0e6cd089f526a2765ac5f356bcc35f1c374b}
/// @uptrace{SWS_CM_11050, 6d86cf6eb4ad392cc434ba9073a121ecad5b59bc}
inline auto ConvertToIdl(::ara::com::sample::radar::AdjustOutput const& source)
{
    ::dds_types::ara::com::sample::Radar_Method_Adjust_Out result;
    result.success = ConvertToIdl(source.success);
    result.effective_position = ConvertToIdl(source.effective_position);
    return result;
}

inline auto ConvertFromIdl(::dds_types::ara::com::sample::Radar_Method_Adjust_Out const& source)
{
    ::ara::com::sample::radar::AdjustOutput result;
    result.success = ConvertFromIdl(source.success);
    result.effective_position = ConvertFromIdl(source.effective_position);
    return result;
}

}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SAMPLE_TYPE_CONVERTER_RADAR_METHOD_ADJUST_OUT_H_
