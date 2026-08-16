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

#ifndef ARA_DIAG_DEM_EVENTS_DEM_DTC_GROUP_H_
#define ARA_DIAG_DEM_EVENTS_DEM_DTC_GROUP_H_

#include <cstdint>
#include <memory>

#include "boost/property_tree/ptree_fwd.hpp"

#include "ara/core/map.h"

#include "common/dtc_error_code.h"
#include "dem/events/dem_dtc_fwd.h"

namespace ara
{
namespace diag
{
namespace dem
{
namespace event
{

/// @brief Identifies the default group that contains all configured DTCs
static const uint32_t kGroupOfAllDTCs = 0xFFFFFF;

/// @brief DemDtcGroup class Implements a unique identifier for a dtc group
///
/// @uptrace{SWS_DM_00064}
class DemDtcGroup
{
public:
    /// @brief Shared pointer fot a dtc group
    using Ptr = std::shared_ptr<DemDtcGroup>;

    /// @brief Initializes this DtcGroup with the content of the provided config
    ///
    /// @param config The configuration extract that defines all information for this dtcgroup
    explicit DemDtcGroup(const boost::property_tree::ptree& config);

    /// @brief This constructor is used to initialize a group based on
    /// a set of existing DTCs. This is necessary for default groups which do not need to be configured
    /// in the DM configuration, such as 0xFFFFFF.
    ///
    /// @param groupNumber The id that uniquely identifies this dtc group
    /// @param dtc The map of dtcs that shall be part of this dtcgroup.
    /// The map identifies dtcs by their id (i.e. udsDtcValue)
    explicit DemDtcGroup(const uint32_t groupNumber, const ara::core::Map<int32_t, std::shared_ptr<DemDtc>>& dtc);
    virtual ~DemDtcGroup() = default;

    /// @brief Clears all DTCs in this DTCGroup
    ///
    /// @return kSuccessful if all Dtcs have been successfully cleared.
    /// If at least one dtc is not allowed to be clered, kClearNotAllowed is returned
    /// @note Note that other cases for return conditions are not yet specified / implemented
    ///
    /// @uptrace{SWS_DM_00116}
    virtual ClearDtcErrorCode Clear();

    /// @brief Returns the GroupNumber parameter for this group
    ///
    /// @return The groupNumber as specified in the config
    uint32_t GetGroupNumber() const noexcept;

    /// @brief Returns the dtc with the given id if
    /// it is part of this group
    ///
    /// @param id identifying a dtc
    /// @note (this is the DEM-internal 'id' not the 'udsDtcValue')
    ///
    /// @return Returns the dtc that matches the given id if is is part of
    /// this dtcGroup or else nullptr
    std::shared_ptr<DemDtc> GetDtc(uint32_t id) const;

    /// @brief Returns an iterator for accessing the dtcs that are part of this group
    ///
    /// @return Returns an iterator that points to the start of the dtc map
    ara::core::Map<uint32_t, std::shared_ptr<DemDtc>>::iterator Begin();

    /// @brief Returns an iterator for accessing the dtcs that are part of this group
    ///
    /// @return Returns an iterator that points to the end of the dtc map
    ara::core::Map<uint32_t, std::shared_ptr<DemDtc>>::iterator End();

    /// @brief Returns the number of DTCs that are part of this group
    ///
    /// @return Number of dtcs in this group
    std::size_t GetDtcCount() const noexcept;

private:
    /// @brief The group number attribute of this dtcGroup
    uint32_t dtcGroupNumber_;

    // TODO(): This should be lower. UDS only allowes two bytes for DTC count.
    // And somewhere it should be checked that not more than 2 bytes of DTCs are configured!
    /// @brief The dtcs that are part of this group
    ara::core::Map<uint32_t, std::shared_ptr<DemDtc>> dtcs_;
};

}  // namespace event
}  // namespace dem
}  // namespace diag
}  // namespace ara

#endif  // ARA_DIAG_DEM_EVENTS_DEM_DTC_GROUP_H_
