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

#ifndef ARA_UCM_MASTER_UCM_DATABASE_H_
#define ARA_UCM_MASTER_UCM_DATABASE_H_

#include "ara/core/result.h"
#include "rapidjson/document.h"
#include "ara/vucm/impl_type_campaignhistoryvectortype.h"
#include "ara/log/logger.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

/// @brief An interface to a database where UCM stores all
/// actions it has performed since its first execution.
/// First implementation will simply use a Json file as a
/// persistent storage for the sake of simplicity.
/// In the future, PER lib might be used instead.
///
/// @uptrace{SWS_UCM_00115, 2f096ac59fbace266d2c5f603dff170f83f63bf2}
/// @uptrace{SWS_UCM_00160, 6a456ed8248f7dbdcadefcc3a881bd76d33fd7d6}
class VpmDatabase
{
public:
    /// @brief Initializes a new instance of this class
    /// which allows to access the UCM database file
    explicit VpmDatabase(const ara::core::String vpmHistoryPath, const ara::ucm::libs::Filesystem& fs)
        : vpmHistoryFile_(vpmHistoryPath)
        , fs_(fs)
    { }

    VpmDatabase(const VpmDatabase&) = delete;
    void operator=(const VpmDatabase&) = delete;

    VpmDatabase(VpmDatabase&&) = default;
    VpmDatabase& operator=(VpmDatabase&&) = default;

    ~VpmDatabase() = default;

    /// @brief Persists the campaign history snapshot to a file
    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
    /// @uptrace{SWS_VUCM_01248, 9270d4f5c3c8a75c5733c1fa690f953c13c0a955}
    ara::core::Result<void> SaveLastSnapshot(const CampaignHistoryVectorType&) const;

private:
    /// @brief Populate the Subordinate Action history of the campaign document
    ///
    /// @uptrace{SWS_VUCM_01248, TODO}
    rapidjson::Value PopulateSubActionHistory(const UCMHistoryVectorType& subsHistory,
        rapidjson::Document::AllocatorType& allocator) const;

    /// @brief Populate the Result history of the campaign document
    ///
    /// @uptrace{SWS_VUCM_01248, TODO}
    rapidjson::Value PopulateCampaignResultHistory(const CampaignResultType& campaignResult,
        rapidjson::Document::AllocatorType& allocator) const;

    /// @brief The file used as our UCM database
    const ara::core::String vpmHistoryFile_;

    /// @brief Logger for logging errors
    const ara::log::Logger& log_{ara::log::CreateLogger("VDTB", "Vpm DataBase", ara::log::LogLevel::kVerbose)};

    /// @brief The list of all actions (and related information) ever executed by UCM
    CampaignHistoryVectorType fullHistory_;

    const ara::ucm::libs::Filesystem& fs_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_MASTER_UCM_DATABASE_H_
