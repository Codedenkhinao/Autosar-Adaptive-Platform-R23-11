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

#ifndef ARA_UCM_PKGMGR_UCM_DATABASE_H_
#define ARA_UCM_PKGMGR_UCM_DATABASE_H_

#include "ara/ucm/impl_type_historyvectortype.h"
#include "ara/core/result.h"
#include "storage/reversible_action.h"
#include "rapidjson/document.h"

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

/// @brief An interface to a database where UCM stores all
/// actions it has performed since its first execution.
/// First implementation will simply use a Json file as a
/// persistent storage for the sake of simplicity.
/// In the future, PER lib might be used instead.
///
/// @uptrace{SWS_UCM_00115, 2f096ac59fbace266d2c5f603dff170f83f63bf2}
/// TODO: Implement AR-111662 and AR-116516
/// @uptrace{SWS_UCM_00160}
class UcmDatabase
{
public:
    /// @brief Initializes a new instance of this class
    /// which allows to access the UCM database file
    explicit UcmDatabase(ara::core::StringView historyPath, const libs::Filesystem& fs) noexcept
        : historyFile_(historyPath)
        , fs_(fs)
    { }

    UcmDatabase(const UcmDatabase&) = delete;
    void operator=(const UcmDatabase&) = delete;

    UcmDatabase(UcmDatabase&&) = default;
    UcmDatabase& operator=(UcmDatabase&&) = default;

    ~UcmDatabase() = default;

    /// @brief Save the actions performed by the UCM
    /// during the current Update sequence
    ///
    /// @uptrace{SWS_UCM_00115, 2f096ac59fbace266d2c5f603dff170f83f63bf2}
    /// @uptrace{SWS_UCM_00303}
    /// @uptrace{SWS_UCM_00271}
    ara::core::Result<void> SaveLastSnapshot(const HistoryVectorType&, const std::uint64_t) const noexcept;

    /// @brief Retrieve all the actions (and related information) performed by the UCM
    /// from the 1st execution of the UCM until the call to this method
    ///
    /// @uptrace{SWS_UCM_00292}
    ara::core::Result<HistoryVectorType> RetrieveUcmFullHistory() noexcept;

    /// Helper to print out what has been inserted in the UCM History file, might be useless
    void HelperPrintJsonDom(const rapidjson::Document) const noexcept;

private:
    rapidjson::Value SerializeAction(rapidjson::MemoryPoolAllocator<>& documentAllocator,
        const HistoryType& action) const noexcept;
    HistoryType DeserializeJsonAction(const rapidjson::Value& jsonAction) noexcept;

    /// @brief The file used as our UCM database
    const ara::core::String historyFile_;

    /// @brief Logger for logging errors
    const ara::log::Logger& log_{ara::log::CreateLogger("UTDB", "Ucm DataBase", ara::log::LogLevel::kVerbose)};

    /// @brief The list of all actions (and related information) ever executed by UCM
    HistoryVectorType fullHistory_;

    const libs::Filesystem& fs_;
};

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_UCM_DATABASE_H_
