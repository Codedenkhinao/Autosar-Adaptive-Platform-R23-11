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

#ifndef ARA_UCM_VPKGMGR_VEHICLE_PACKAGE__H_
#define ARA_UCM_VPKGMGR_VEHICLE_PACKAGE__H_

#include <boost/filesystem.hpp>
#include <boost/property_tree/ptree.hpp>
#include <boost/property_tree/xml_parser.hpp>

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/vucm/impl_type_swpackagedescvectortype.h"
#include "ara/vucm/vehicledriverapplicationinterface_skeleton.h"
#include "extraction/filesystem.h"
#include "rollout_step.h"

namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace vpkgmgr
{

// workaround until AR-122654 is resolved, then SwPackageDesc(Vector)Type can be used again
struct SwPackageMetadata
{
    ::ara::ucm::SwNameType name;
    ::ara::ucm::StrongRevisionLabelString version;
    ara::core::String typeApproval;
    ara::core::String releaseNotes;
    ara::core::String license;
    ::ara::ucm::ActionType packageAction;
    uint32_t duration;
    uint64_t size;
};

class VehiclePackage
{

public:
    /// @brief Initialize a vehicle package
    ///
    /// @param vpManifestpath The full file path to the vehicle package manifest file
    /// @param swpManifestpath The full file path to the software package manifest file
    /// @param tree The boost datat structure property tree of the vehicle package manifest
    ///
    VehiclePackage(const boost::property_tree::ptree tree,
        const ara::core::Map<ara::core::String, ara::ucm::TransferIdType>& swpNameToTidForTransfer,
        std::atomic_uint32_t& swpToTransferToSubordinateCounter,
        std::atomic_uint32_t& swpToProcessCounter,
        ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo,
        ara::core::String const& logPrefix,
        log::Logger& log);

    /// @brief Return the absolute path to the vehicle package manifest file
    ///
    /// @returns Absolute path to the location where he vehicle package manifest file is
    ara::core::StringView GetAbsPath() const noexcept;

    /// @brief Parse the manifest to find all the names of all SWP to be transferred/processed
    ///
    /// @returns a pair of vectors containing both lists (1 for transfer, 1 for process)
    std::pair<ara::vucm::SwNameVersionVectorType, ara::vucm::SwNameVersionVectorType> SwpNameList() const;

    /// @brief Parse the manifest to find all the UCM IDs
    ///
    /// @returns A vector of UCM IDs
    ara::core::Vector<ara::core::String> UcmIdList() const;

    /// @brief
    ara::core::Vector<RolloutStep> CreateRolloutSteps() const;

    /// @brief Report Campaign info contained in the manifests
    void ReadSwpkgDescriptionFromManifest();

    /// @brief Parse the SWP Manifest included in the Vehicle Package to retrieve the size of the passed SWP
    ///
    /// @return Returns the Software Package size
    bool GetSwpSize(const ara::core::String softwarePackageName, std::uint64_t& softwarePackageSize) const;

    /// @brief
    void ReadNotificationAndApprovalInfo();

    /// @brief Checks whether dependency is configured or not, if configured proceeds with validation of dependency.
    ///
    /// @returns True if missing dependency check is passed else false
    bool ValidateMissingDependency();

    /// @uptrace{SWS_VUCM_01228, ec62da030e1ce617259df601fb85732376fa773f}
    ///@brief Check whether at least one Processing action has been started
    bool IsProcessingStarted() const;

    ///@brief Approval information
    ara::core::Map<ara::core::String, ara::core::String> notificationToApproval_;

    /// @brief List of Rollout Steps in the campaign
    ara::core::Vector<RolloutStep> rolloutStepVector_;

    /// @brief List of Software packages hanlded in the campaign
    // workaround until AR-122654 is resolved, then SwPackageDesc(Vector)Type can be used again
    ara::core::Vector<SwPackageMetadata> swPackages_;

    ///
    ara::ucm::TransferIdType GetTransferId() const;

private:
    /// @brief A recursive function to parse the boost ptree object from arxml with multiplicity
    ///
    /// @param ptree The property tree to look into
    /// @param node The requested node
    ///
    /// @returns A vector of instances of the node requested
    ara::core::Vector<boost::property_tree::ptree> PtreeDiver(const boost::property_tree::ptree& ptree,
        const ara::core::String& node) const;

    /// @brief A function to collect process step references from vehicle package and pairs with corresponding ucm
    /// subordinate.
    ///
    /// @param swpSteps Vector of property tree to look into software package steps
    /// @param ucmRef The ucm reference
    void MapProcessRef(const ara::core::Vector<boost::property_tree::ptree> swpSteps, String ucmRef);

    /// @brief A function to collect transfer step references from vehicle package and pairs with corresponding ucm
    /// subordinate.
    ///
    /// @param swpSteps Vector of property tree to look into software package steps
    /// @param ucmRef The ucm reference
    void MapTransferRef(const ara::core::Vector<boost::property_tree::ptree> swpSteps, String ucmRef);

    /// @brief A function to verify software cluster dependency and conflicts
    ///
    /// @param ucmId Ucm subordinate identifier of which software cluster dependency needs to be verified
    /// @param packageName The software package name
    ///
    /// @returns True if verification of software cluster dependency is passed, else false
    bool Verification(ara::core::String ucmId, ara::core::String packageName);

    /// @brief A function to validate software cluster dependency
    ///
    /// @param ucmId Ucm subordinate identifier of which software cluster dependency needs to be verified
    /// @param ptree The property tree to look into
    ///
    /// @returns True if verification of software cluster dependency is passed, else false
    bool ValidateDepends(ara::core::String ucmId, const boost::property_tree::ptree& ptree);

    /// @brief A function to validate software cluster conflits
    ///
    /// @param ucmId Ucm subordinate identifier of which software cluster conflicts needs to be verified
    /// @param ptree The property tree to look into
    ///
    /// @returns True if verification of software cluster conflicts is passed, else false
    bool ValidateConflicts(ara::core::String ucmId, const boost::property_tree::ptree& ptree);

    ///@brief Stores the property tree of the vehicle package manifest
    boost::property_tree::ptree tree_;

    ///@brief map used by the transfer actions to know on which TransferId to operate
    const ara::core::Map<ara::core::String, ara::ucm::TransferIdType>& swpNameToTidForTransfer_;

    /// @brief UCM model FQN (fully qualified name) to UCM-ID mapping
    /// Key: FQN from the model
    /// Value: unique ucm identifier (UCM-ID)
    ara::core::Map<ara::core::String, ara::core::String> ucmRefToUcmId_;

    /// @brief Stores the Ucm Id and corresponding software package to be tranferred.
    ara::core::Vector<std::pair<ara::core::String, ara::core::String>> ucmRefToSwPackages;

    ///@brief Stores the number of swps left to be transferred to UCM Subordinates
    std::atomic_uint32_t& swpToTransferToSubordinateCounter_;

    ///@brief Stores the number of swps left to be processed by UCM Subordinates
    std::atomic_uint32_t& swpToProcessCounter_;

    ///@brief Stores the ucm subordinate id and software cluster information
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo_;

    /// @brief For logging errors related with ucm service.
    ara::core::String const logPrefix_;
    log::Logger& log_;
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_VEHICLE_PACKAGE__H_
