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

#ifndef ARA_DIAG_DEM_EVENTS_DEM_DIAGNOSTIC_COMMON_PROPS_H_
#define ARA_DIAG_DEM_EVENTS_DEM_DIAGNOSTIC_COMMON_PROPS_H_

#include <cstdint>
#include <memory>

#include "boost/property_tree/ptree.hpp"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief DemDiagnosticCommonProps class implements the set of common properties that are
/// shared among a diagnostic extract
class DemDiagnosticCommonProps
{
public:
    using Ptr = std::shared_ptr<DemDiagnosticCommonProps>;

    /// @brief Creates DiagnosticCommonProps object by parsing the "DiagnosicCommonProps"
    /// element in the config
    ///
    /// @param config The config extract defining the common diagnostic properties
    explicit DemDiagnosticCommonProps(const boost::property_tree::ptree& config);
    virtual ~DemDiagnosticCommonProps() = default;

    /// @brief Returns if not only all but also single DTCs can be cleared accoring to the diagnostic
    /// common properties, i.e. if "clearDTCLimitation" is set to "allSupportedDtcs"
    ///
    /// @return true if not only all dtcs at once but also single dtcs can be cleared
    ///
    /// @uptrace{SWS_DM_00159}
    /// @uptrace{SWS_DM_00160}
    bool IsClearSingleDTCAllowed() const noexcept;

private:
    /// @brief This value is used to save the "clearDtcLimitation" setting defined in the config.
    /// If isClearSingleDTCAllowed_ is true, single dtcs can be cleared
    /// If isClearSingleDTCAllowed_ is false, only all dtcs can be cleared at once
    bool isClearSingleDTCAllowed_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  /// ARA_DIAG_DEM_EVENTS_DEM_DIAGNOSTIC_COMMON_PROPS_H_
