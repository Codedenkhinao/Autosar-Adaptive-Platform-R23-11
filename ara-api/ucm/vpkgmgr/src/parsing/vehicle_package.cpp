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

#include <algorithm>
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/xml_parser.hpp>

#include "ara/log/logger.h"
#include "campaign_steps/constants.h"
#include "rollout_step.h"
#include "vehicle_package.h"

namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

VehiclePackage::VehiclePackage(const boost::property_tree::ptree tree,
    const ara::core::Map<ara::core::String, TransferIdType>& swpNameToTidForTransfer,
    std::atomic_uint32_t& swpToTransferToSubordinateCounter,
    std::atomic_uint32_t& swpToProcessCounter,
    ara::core::Map<ara::core::String, ara::core::Vector<ara::ucm::SwClusterInfoType>> ucmIdClusterInfo,
    ara::core::String const& logPrefix,
    log::Logger& log)
    : tree_(tree)
    , swpNameToTidForTransfer_(swpNameToTidForTransfer)
    , swpToTransferToSubordinateCounter_(swpToTransferToSubordinateCounter)
    , swpToProcessCounter_(swpToProcessCounter)
    , ucmIdClusterInfo_{ucmIdClusterInfo}
    , logPrefix_{logPrefix}
    , log_{log}
{
    const auto& ucmDescriptions = PtreeDiver(tree_, arxml::kUcmDescriptionTag);
    std::transform(ucmDescriptions.begin(),
        ucmDescriptions.end(),
        std::inserter(ucmRefToUcmId_, ucmRefToUcmId_.end()),
        [&](const auto& ucmDescription) {
            std::pair<ara::core::String, ara::core::String> ucmRefToUcmId{
                ucmDescription.get_child(arxml::kShortNameTag).data(),
                ucmDescription.get_child(arxml::kIdentifierTag).data()};
            return ucmRefToUcmId;
        });

    // creates and stores a ptree which is a collection of all the RolloutSteps contained in the
    // vehicle_package_manifest ptree
    rolloutStepVector_ = CreateRolloutSteps();
}

ara::core::Vector<RolloutStep> VehiclePackage::CreateRolloutSteps() const
{
    const auto& vehicleRolloutSteps = PtreeDiver(tree_, arxml::kVehicleRolloutStepTag);
    ara::core::Vector<RolloutStep> rolloutStepVector;
    std::transform(vehicleRolloutSteps.begin(),
        vehicleRolloutSteps.end(),
        std::back_inserter(rolloutStepVector),
        [&](const auto& vehicleRolloutStep) {
            RolloutStep rolloutStep{vehicleRolloutStep,
                swpNameToTidForTransfer_,
                ucmRefToUcmId_,
                swpToTransferToSubordinateCounter_,
                swpToProcessCounter_};
            return rolloutStep;
        });

    return rolloutStepVector;
}

std::pair<ara::vucm::SwNameVersionVectorType, ara::vucm::SwNameVersionVectorType> VehiclePackage::SwpNameList() const
{
    std::pair<ara::vucm::SwNameVersionVectorType, ara::vucm::SwNameVersionVectorType> swpsToTransferAndProcess;
    const auto& transferRefs = PtreeDiver(tree_, arxml::kTransferRefTag);
    const auto& processRefs = PtreeDiver(tree_, arxml::kProcessRefTag);

    // TODO: AR-122671
    // Fill version with information from vehicle package arxml

    std::transform(transferRefs.begin(),
        transferRefs.end(),
        std::back_inserter(swpsToTransferAndProcess.first),
        [](const auto& transferRef) -> ara::ucm::SwNameVersionType {
            return {transferRef.data(), "0.0.0"};
        });

    std::transform(processRefs.begin(),
        processRefs.end(),
        std::back_inserter(swpsToTransferAndProcess.second),
        [](const auto& processRef) -> ara::ucm::SwNameVersionType {
            return {processRef.data(), "0.0.0"};
        });

    return swpsToTransferAndProcess;
}

ara::core::Vector<ara::core::String> VehiclePackage::UcmIdList() const
{
    ara::core::Vector<ara::core::String> ucmIdVector;
    std::transform(ucmRefToUcmId_.begin(), ucmRefToUcmId_.end(), std::back_inserter(ucmIdVector), [](const auto& p) {
        return p.second;
    });

    for (const auto& id : ucmIdVector) {
        log_.LogDebug() << logPrefix_ << "Manifest content UCM ID:" << id;
    }
    return ucmIdVector;
}

bool VehiclePackage::GetSwpSize(const ara::core::String softwarePackageName, std::uint64_t& softwarePackageSize) const
{
    softwarePackageSize = 0;
    const bool isPackagePresent = std::any_of(
        swPackages_.begin(), swPackages_.end(), [softwarePackageName, &softwarePackageSize](const auto& swPackage) {
            if (swPackage.name == softwarePackageName) {
                softwarePackageSize = swPackage.size;
                return true;
            }
            return false;
        });

    if (isPackagePresent) {
        log_.LogDebug() << logPrefix_ << ara::core::String(__func__) << ":" << softwarePackageName
                        << "size:" << softwarePackageSize;
        return true;
    }

    log_.LogError() << logPrefix_ << "no Software Package size matches for swp" << softwarePackageName;
    return false;
}

ara::core::Vector<boost::property_tree::ptree> VehiclePackage::PtreeDiver(const boost::property_tree::ptree& ptree,
    const ara::core::String& node) const
{
    ara::core::Vector<boost::property_tree::ptree> holder;
    for (auto& pos : ptree) {
        // check for requested node
        if (pos.first == node) {
            // if found save the node
            holder.emplace_back(pos.second);
        } else {
            // if not go one level deeper
            const auto v = VehiclePackage::PtreeDiver(pos.second, node);
            if (!v.empty())
                holder.insert(holder.end(), v.begin(), v.end());
        }
    }

    return holder;
}

void VehiclePackage::ReadSwpkgDescriptionFromManifest()
{
    // TODO: When AR-122654 is resolved, add missing items again
    // Split the single swpackages in a vector of different trees
    const ara::core::Vector<boost::property_tree::ptree> swPackagesTrees
        = VehiclePackage::PtreeDiver(tree_, arxml::kSoftwarePackageTag);

    // For each swpkg tree
    for (auto const& swPackagesTree : swPackagesTrees) {

        // Get the swpkg name and size
        SwPackageMetadata desc;
        desc.name = swPackagesTree.get<String>(arxml::kShortNameTag);
        desc.size = swPackagesTree.get<uint64_t>(arxml::kCompressedSoftwarePackageSizeTag);

        // Find the sw cluster node tree
        const auto swClTrees = VehiclePackage::PtreeDiver(tree_, arxml::kSoftwareClusterTag);

        // Get the sw cluster version, type-approval, license, release notes
        if (swClTrees.empty()) {
            log_.LogDebug() << logPrefix_ << "Cannot find Software Cluster in Software Package";
        } else {
            desc.version = swClTrees[0].get<std::string>(arxml::kVersionTag).c_str();
            desc.typeApproval = swClTrees[0].get<std::string>(arxml::kTypeApprovalTag).c_str();
            desc.license = swClTrees[0].get_child(arxml::kLicenseRefsTag).get_child(arxml::kLicenseRefTag).data();
            desc.releaseNotes = swClTrees[0].get_child(arxml::kReleseNotesRefTag).data();
        }

        swPackages_.emplace_back(desc);
    }  // For each swpkg tree

    return;
}

void VehiclePackage::MapProcessRef(const ara::core::Vector<boost::property_tree::ptree> swpSteps, String ucmRef)
{
    std::pair<ara::core::String, ara::core::String> processRefPair;
    for (auto const& swpStep : swpSteps) {
        if (swpStep.get_child_optional(arxml::kProcessRefTag)) {
            String swPkg = swpStep.get<String>(arxml::kProcessRefTag).c_str();
            uint8_t pos = swPkg.find_last_of("/");
            swPkg = swPkg.substr(pos + 1);
            processRefPair.first = ucmRef;
            processRefPair.second = swPkg;
            ucmRefToSwPackages.push_back(processRefPair);
        }
    }
}

void VehiclePackage::MapTransferRef(const ara::core::Vector<boost::property_tree::ptree> swpSteps, String ucmRef)
{
    std::pair<ara::core::String, ara::core::String> transferRefPair;
    for (auto const& swpStep : swpSteps) {
        const ara::core::Vector<boost::property_tree::ptree> transfers
            = VehiclePackage::PtreeDiver(swpStep, arxml::kTransfersTag);
        for (auto const& transfer : transfers) {
            const ara::core::Vector<boost::property_tree::ptree> storings
                = VehiclePackage::PtreeDiver(transfer, arxml::kSoftwarePackageStoringTag);
            for (auto const& storing : storings) {
                const ara::core::Vector<boost::property_tree::ptree> transferRefs
                    = VehiclePackage::PtreeDiver(storing, arxml::kTransferRefsTag);
                for (auto const& transferRef : transferRefs) {
                    for (auto const& data : transferRef) {
                        String swPkg = data.second.data();
                        uint8_t pos = swPkg.find_last_of("/");
                        swPkg = swPkg.substr(pos + 1);
                        transferRefPair.first = ucmRef;
                        transferRefPair.second = swPkg;
                        ucmRefToSwPackages.push_back(transferRefPair);
                    }
                }
            }
        }
    }
}

bool VehiclePackage::ValidateMissingDependency()
{
    String ucmId;
    const ara::core::Vector<boost::property_tree::ptree> dependency
        = VehiclePackage::PtreeDiver(tree_, arxml::kDependsTag);
    const ara::core::Vector<boost::property_tree::ptree> conflicts
        = VehiclePackage::PtreeDiver(tree_, arxml::kConflictsTag);
    if (dependency.empty() && conflicts.empty()) {
        log_.LogInfo() << logPrefix_ << "There are no dependency defined for any software cluster";
        return true;
    }
    const ara::core::Vector<boost::property_tree::ptree> ucmSteps
        = VehiclePackage::PtreeDiver(tree_, arxml::kUcmStepsTag);
    for (auto const& ucmStep : ucmSteps) {
        uint8_t pos;
        ucmId = ucmStep.get<String>(arxml::kUcmRefTag).c_str();
        pos = ucmId.find_last_of("/");
        ucmId = ucmId.substr(pos + 1);
        const ara::core::Vector<boost::property_tree::ptree> swpSteps
            = VehiclePackage::PtreeDiver(ucmStep, arxml::kSoftwarePackageStepTag);
        MapTransferRef(swpSteps, ucmId);
        MapProcessRef(swpSteps, ucmId);
    }

    std::sort(ucmRefToSwPackages.begin(), ucmRefToSwPackages.end());
    ucmRefToSwPackages.erase(
        std::unique(ucmRefToSwPackages.begin(), ucmRefToSwPackages.end()), ucmRefToSwPackages.end());
    for (auto const& ucmRefToSwPackage : ucmRefToSwPackages) {
        log_.LogInfo() << logPrefix_ << "Ucm ShortName :" << ucmRefToSwPackage.first;
        log_.LogInfo() << logPrefix_ << "Sw Package Name :" << ucmRefToSwPackage.second;
        // Fetching Ucm Identifier
        const ara::core::Vector<boost::property_tree::ptree> ucmIds
            = VehiclePackage::PtreeDiver(tree_, arxml::kUcmDescriptionTag);
        auto ucm = std::find_if(ucmIds.begin(), ucmIds.end(), [&](boost::property_tree::ptree ucms) {
            return ucmRefToSwPackage.first == ucms.get<String>(arxml::kShortNameTag).c_str();
        });
        if (!Verification((*ucm).get<String>(arxml::kIdentifierTag).c_str(), ucmRefToSwPackage.second)) {
            log_.LogInfo() << logPrefix_ << "Dependency Check Failed for UCM :" << ucmId;
            return false;
        }
        log_.LogInfo() << logPrefix_ << "Dependency Check Passed for UCM :" << ucmId;
    }
    return true;
}

bool VehiclePackage::Verification(ara::core::String ucmId, ara::core::String packageName)
{
    // Split the single swpackages in a vector of different trees
    const ara::core::Vector<boost::property_tree::ptree> swPackagesTrees
        = VehiclePackage::PtreeDiver(tree_, arxml::kSoftwarePackageTag);

    // For each swpkg tree
    for (auto const& swPackagesTree : swPackagesTrees) {
        // Get the swpkg name
        String name = swPackagesTree.get<String>(arxml::kShortNameTag);
        if (packageName == name) {
            std::string softwareClusterRefTag = swPackagesTree.get<String>(arxml::kSoftwareClusterRefTag).c_str();
            uint8_t pos = softwareClusterRefTag.find_last_of("/");
            softwareClusterRefTag = softwareClusterRefTag.substr(pos + 1);

            // Find the sw cluster node tree
            const auto swclTrees = VehiclePackage::PtreeDiver(tree_, arxml::kSoftwareClusterTag);
            for (auto const& swclTree : swclTrees) {
                if (softwareClusterRefTag == swclTree.get<std::string>(arxml::kShortNameTag).c_str()) {
                    log_.LogInfo() << logPrefix_ << "Software Cluster Name :"
                                   << swclTree.get<std::string>(arxml::kShortNameTag).c_str();
                    log_.LogInfo() << logPrefix_ << "Software Cluster Version :"
                                   << swclTree.get<std::string>(arxml::kVersionTag).c_str();
                    if (!ValidateConflicts(ucmId, swclTree) || !ValidateDepends(ucmId, swclTree)) {
                        return false;
                    }
                    break;
                }
            }
            break;
        }
    }
    return true;
}

bool VehiclePackage::ValidateConflicts(ara::core::String ucmId, const boost::property_tree::ptree& ptree)
{
    log_.LogInfo() << logPrefix_ << __func__;
    bool swclFound = false;
    bool result = true;

    auto idClusterInfo = std::find_if(
        ucmIdClusterInfo_.begin(), ucmIdClusterInfo_.end(), [&](const auto& info) { return info.first == ucmId; });
    if (idClusterInfo == ucmIdClusterInfo_.end()) {
        log_.LogInfo() << logPrefix_ << "UCM subordinate not found - UCMID :" << ucmId;
        return false;
    }
    const auto depends = VehiclePackage::PtreeDiver(ptree, arxml::kConflictsTag);
    for (auto& depend : depends) {
        String mainOperator = "";
        if (depend.get_child_optional(arxml::kOperatorTag)) {
            mainOperator = depend.get<String>(arxml::kOperatorTag).c_str();
        }
        const auto parts = VehiclePackage::PtreeDiver(depend, arxml::kPartsTag);
        for (auto const& part : parts) {
            const auto formulas = VehiclePackage::PtreeDiver(part, arxml::kSoftwareClusterDependencyFormulaTag);
            for (auto const& formula : formulas) {
                String secondOperator = "";
                if (formula.get_child_optional(arxml::kOperatorTag)) {
                    secondOperator = formula.get<String>(arxml::kOperatorTag).c_str();
                }
                const auto dependencyFormulaParts = VehiclePackage::PtreeDiver(formula, arxml::kPartsTag);
                for (auto const& formulaPart : dependencyFormulaParts) {
                    const auto dependencies
                        = VehiclePackage::PtreeDiver(formulaPart, arxml::kSoftwareClusterDependencyCompareConditionTag);
                    for (auto const& dependency : dependencies) {
                        String compareType = dependency.get<String>(arxml::kCompareTypeTag).c_str();
                        log_.LogInfo() << logPrefix_ << "CompareType :" << compareType;
                        String conflictingSoftwareCluster
                            = dependency.get<String>(arxml::kSoftwareClusterRefTag).c_str();
                        uint8_t pos = conflictingSoftwareCluster.find_last_of("/");
                        conflictingSoftwareCluster = conflictingSoftwareCluster.substr(pos + 1);
                        String conflictingSoftwareClusterVersion = dependency.get<String>(arxml::kVersionTag).c_str();
                        log_.LogInfo() << logPrefix_ << "Conflicting Software Cluster :" << conflictingSoftwareCluster;
                        log_.LogInfo() << logPrefix_
                                       << "Conflicting Software Cluster Version :" << conflictingSoftwareClusterVersion;

                        for (auto& swInfo : (*idClusterInfo).second) {
                            log_.LogInfo() << logPrefix_ << "Swcl Name =" << swInfo.name;
                            log_.LogInfo() << logPrefix_ << "Swcl Version =" << swInfo.version;
                            if (conflictingSoftwareCluster == swInfo.name) {
                                swclFound = true;
                                if (compareType == "IS-LESS-THAN") {
                                    if (swInfo.version < conflictingSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = false;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = true;
                                    }
                                } else if (compareType == "IS-GREATER-THAN") {
                                    if (swInfo.version > conflictingSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = false;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = true;
                                    }
                                } else if (compareType == "IS-GREATER-THAN-OR-EQUAL") {
                                    if (swInfo.version >= conflictingSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = false;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = true;
                                    }
                                } else if (compareType == "IS-LESS-THAN-OR-EQUAL") {
                                    if (swInfo.version <= conflictingSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = false;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = true;
                                    }
                                } else {
                                    if (swInfo.version == conflictingSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = false;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << conflictingSoftwareCluster
                                            << "of vesion" << conflictingSoftwareClusterVersion;
                                        result = true;
                                    }
                                }
                                break;
                            }
                        }
                        // Checking whether dependent software cluster present or not.
                        if (swclFound == false) {
                            log_.LogInfo() << logPrefix_ << "Dependency check passed as Conflicted software cluster :"
                                           << conflictingSoftwareCluster << "not found.";
                            result = true;
                        }
                        // Breaking the loop depends on logical operators and result
                        if ((secondOperator == "LOGICAL-OR" && result == true)
                            || (secondOperator == "LOGICAL-AND" && result == false)) {
                            break;
                        }
                    }
                }
                // Breaking the loop depends on logical operators and result.
                if ((mainOperator == "LOGICAL-OR" && result == true)
                    || (mainOperator == "LOGICAL-AND" && result == false)) {
                    break;
                }
            }
        }
    }
    return result;
}

bool VehiclePackage::ValidateDepends(ara::core::String ucmId, const boost::property_tree::ptree& ptree)
{
    log_.LogInfo() << logPrefix_ << __func__;
    bool swclFound = false;
    bool result = true;
    String mainOperator = "";
    String secondOperator = "";

    auto idClusterInfo = std::find_if(
        ucmIdClusterInfo_.begin(), ucmIdClusterInfo_.end(), [&](const auto& info) { return info.first == ucmId; });
    if (idClusterInfo == ucmIdClusterInfo_.end()) {
        log_.LogInfo() << logPrefix_ << "UCM subordinate not found - UCMID :" << ucmId;
        return false;
    }
    const auto depends = VehiclePackage::PtreeDiver(ptree, arxml::kDependsTag);
    for (auto& depend : depends) {
        if (depend.get_child_optional(arxml::kOperatorTag)) {
            mainOperator = depend.get<String>(arxml::kOperatorTag).c_str();
        }
        const auto parts = VehiclePackage::PtreeDiver(depend, arxml::kPartsTag);
        for (auto const& part : parts) {
            const auto formulas = VehiclePackage::PtreeDiver(part, arxml::kSoftwareClusterDependencyFormulaTag);
            for (auto const& formula : formulas) {
                if (formula.get_child_optional(arxml::kOperatorTag)) {
                    secondOperator = formula.get<String>(arxml::kOperatorTag).c_str();
                }
                const auto dependencyFormulaParts = VehiclePackage::PtreeDiver(formula, arxml::kPartsTag);
                for (auto const& formulaPart : dependencyFormulaParts) {
                    const auto dependencies
                        = VehiclePackage::PtreeDiver(formulaPart, arxml::kSoftwareClusterDependencyCompareConditionTag);
                    for (auto const& dependency : dependencies) {
                        String compareType = dependency.get<String>(arxml::kCompareTypeTag).c_str();
                        log_.LogInfo() << logPrefix_ << "CompareType :" << compareType;
                        String dependentSoftwareCluster = dependency.get<String>(arxml::kSoftwareClusterRefTag).c_str();
                        uint8_t pos = dependentSoftwareCluster.find_last_of("/");
                        dependentSoftwareCluster = dependentSoftwareCluster.substr(pos + 1);
                        String dependentSoftwareClusterVersion = dependency.get<String>(arxml::kVersionTag).c_str();
                        log_.LogInfo() << logPrefix_ << "Dependent Software Cluster :" << dependentSoftwareCluster;
                        log_.LogInfo() << logPrefix_
                                       << "Dependent Software Cluster Version :" << dependentSoftwareClusterVersion;
                        for (auto& swInfo : (*idClusterInfo).second) {
                            log_.LogInfo() << logPrefix_ << "Swcl Name =" << swInfo.name;
                            log_.LogInfo() << logPrefix_ << "Swcl Version =" << swInfo.version;
                            if (dependentSoftwareCluster == swInfo.name) {
                                swclFound = true;
                                if (compareType == "IS-LESS-THAN") {
                                    if (swInfo.version < dependentSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = true;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = false;
                                    }
                                } else if (compareType == "IS-GREATER-THAN") {
                                    if (swInfo.version > dependentSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = true;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = false;
                                    }
                                } else if (compareType == "IS-GREATER-THAN-OR-EQUAL") {
                                    if (swInfo.version >= dependentSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = true;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = false;
                                    }
                                } else if (compareType == "IS-LESS-THAN-OR-EQUAL") {
                                    if (swInfo.version <= dependentSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = true;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = false;
                                    }
                                } else {
                                    if (swInfo.version == dependentSoftwareClusterVersion) {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check passed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = true;
                                    } else {
                                        log_.LogInfo()
                                            << logPrefix_ << "Dependency check failed for" << dependentSoftwareCluster
                                            << "of vesion" << dependentSoftwareClusterVersion;
                                        result = false;
                                    }
                                }
                                break;
                            }
                        }
                        // Checking whether dependent software cluster present or not.
                        if (swclFound == false) {
                            log_.LogInfo() << logPrefix_ << "Dependency check failed as dependent software cluster :"
                                           << dependentSoftwareCluster << "not found.";
                            result = false;
                        }
                        // Breaking the loop depends on logical operators and result
                        if ((secondOperator == "LOGICAL-OR" && result == true)
                            || (secondOperator == "LOGICAL-AND" && result == false)) {
                            break;
                        }
                    }
                }
                // Breaking the loop depends on logical operators and result.
                if ((mainOperator == "LOGICAL-OR" && result == true)
                    || (mainOperator == "LOGICAL-AND" && result == false)) {
                    break;
                }
            }
        }
    }
    return result;
}

void VehiclePackage::ReadNotificationAndApprovalInfo()
{
    const auto driverNoticationNodes = VehiclePackage::PtreeDiver(tree_, arxml::kVehicleDriverNotificationTag);

    if (driverNoticationNodes.empty()) {
        return;
    }

    for (auto const& instance : driverNoticationNodes) {
        //<NOTIFICATION-STATE><APPROVAL-REQUIRED>
        // e.g. <TRANSFER><true>
        notificationToApproval_.emplace(
            std::pair<String, String>(instance.get_child(arxml::kNotificationStateTag).data(),
                instance.get_child(arxml::kApprovalRequiredTag).data()));
    }
}

bool VehiclePackage::IsProcessingStarted() const
{
    return std::any_of(rolloutStepVector_.begin(), rolloutStepVector_.end(), [](const auto& rolloutStepInstance) {
        return rolloutStepInstance.IsProcessingStarted();
    });
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
