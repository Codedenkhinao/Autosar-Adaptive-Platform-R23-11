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

// std
// boost
#include "boost/property_tree/json_parser.hpp"
#include "boost/property_tree/ptree.hpp"
// ara
#include "ara/com/instance_identifier.h"
#include "ara/core/string.h"
// ucm-libs
#include "extraction/lib_poco_zip_extractor.h"  // LibPocoZipExtractor
#include "transfer/map_of_serial_id_to_ptr.h"  // TransferIdToSoftwarePackageFactory
// pkgmgr
#include "executors/executor_of_activate.h"  // ExecutorOfActivate
#include "executors/executor_of_cleanup.h"  // ExecutorOfCleanup
#include "executors/executor_of_process_sw_package.h"  // ExecutorOfProcessSwPackage
#include "executors/executor_of_rollback.h"  // ExecutorOfRollback
#include "executors/executor_of_verify.h"  // ExecutorOfVerify
#include "fsm/fsm_manager.h"  // FsmManager RecoverStateAtStartup
#include "fsm/package_manager_state.h"  // ara::ucm::PackageManagerState
#include "package_manager/package_manager.h"  // PackageManager
#include "package_manager_impl/package_manager_impl.h"  // PackageManagerImpl
#include "parsing/software_cluster_manifest_parser.h"  // SoftwareClusterManifestParser
#include "parsing/software_package_manifest_parser.h"  // SoftwarePackageManifestParser
#include "parsing/software_package_parser_impl.h"  // SoftwarePackageParserImpl
#include "sm/sm_service.h"  // UpdateRequestService
#include "software_package_manager.h"  // SoftwarePackageManager
#include "storage/filesystem_swcl_manager.h"  // FileSystemSWCLManager
#include "storage/per_current_status_storage.h"  // CurrentStatusKvs
#include "ucm_internal_info.h"
// current
#include "package_management_application.h"
#include "storage/action_generator.h"  // ActionGenerator

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

// a directory where applications are installed
core::String kInstallDirectory{"/sysroot/var/lib/apd_ucm/swcls"};
core::StringView kTemporaryDirectory{"/sysroot/var/lib/apd_ucm/swps"};
const core::String persistenceFile{"/sysroot/opt/package_manager/var/kvsdatabase.json"};
core::StringView historyFile{"/sysroot/var/lib/apd_ucm/HISTORY.json"};
core::StringView processesListFile{"/sysroot/var/lib/apd_ucm/PROCESSES.json"};
const ara::core::InstanceSpecifier portSpecifier{"package_manager/package_manager_root/PackageManagementPPort"};
core::StringView currentStatusPerFileName{"package_manager/package_manager_root/SwPackageCurrentStatusPRPort"};
const ara::core::String kSwPackageTransferStatusPRPort{
    "package_manager/package_manager_root/SwPackageTransferStatusPRPort"};

PackageManagementApplication::PackageManagementApplication() noexcept
    : log_{ara::log::CreateLogger("UCMR", "UCM Runtime context", ara::log::LogLevel::kVerbose)}
    , cr_{fs_}
{ }
bool PackageManagementApplication::OnInitialize() noexcept
{
    log_.LogDebug() << "Initializing Package Management Application...";
    const ara::com::InstanceIdentifierContainer instanceIDs = ara::com::runtime::ResolveInstanceIDs(portSpecifier);
    if (instanceIDs.empty()) {
        log_.LogFatal() << "No InstanceIdentifiers resolved from provided InstanceSpecifier " << portSpecifier;
        return false;
    }

    // get ucm identifier from machine manifest
    const auto getUcmIdResult = GetUcmId(machineManifestPath_);
    if (!getUcmIdResult.HasValue()) {
        log_.LogFatal() << "Cannot get the UCM id, error:" << getUcmIdResult.Error().Value();
        return false;
    }

    // Create a service
    service_ = std::make_unique<PackageManager>(instanceIDs[0]);

    if (!service_) {
        log_.LogFatal() << "Failed to connect to the UCM ServiceInterface";
        return false;
    }

    auto swclManager = std::make_unique<FileSystemSWCLManager>(
        historyFile, kInstallDirectory, kTemporaryDirectory, processesListFile, fs_, scmp_);

    auto swpkgParser{std::make_unique<SoftwarePackageParserImpl>(cr_, scmp_, spmp_)};

    auto executorOfActivate = std::make_unique<ExecutorOfActivate>();
    auto executorOfCleanup = std::make_unique<ExecutorOfCleanup>();
    auto executorOfProcessSwPackage = std::make_unique<ExecutorOfProcessSwPackage>();
    auto executorOfRollback = std::make_unique<ExecutorOfRollback>();
    auto executorOfVerify = std::make_unique<ExecutorOfVerify>();
    const auto currentStatusKVS = CurrentStatusKvs(currentStatusPerFileName);
    ara::core::Vector<ara::core::String> swclPaths;
    PackageManagementStatusType perStatus;
    std::tie(perStatus, swclPaths) = currentStatusKVS.GetStatus();

    auto swpManager = std::make_unique<SoftwarePackageManager>(kTemporaryDirectory,
        std::make_unique<libs::LibPocoZipExtractor>(fs_),
        std::move(swpkgParser),
        std::make_unique<libs::TransferIdToSoftwarePackageFactory>(),
        libs::TransferStatusKvs(kSwPackageTransferStatusPRPort),
        currentStatusKVS,
        fs_);

    auto smService = std::make_unique<UpdateRequestService>();

    auto fsmManager = std::make_unique<FsmManager>(
        fs_,
        [&](const PackageManagementStatusType& status) {
            /// @uptrace{SWS_UCM_00019, 97c8a7256177feab50e911d1ddd59c2da151c094}
            if (service_) {
                service_->CurrentStatus.Update(status);
            }
        },
        currentStatusKVS,
        perStatus,
        FinalActionType::Commit,
        // managers
        *swclManager,
        *swpManager,
        // executors
        *executorOfActivate,
        *executorOfCleanup,
        *executorOfProcessSwPackage,
        *executorOfRollback,
        *executorOfVerify,
        // sm service
        *smService);

    const UcmInternalInfo configuration{libs::Version("1.0.0"), persistenceFile, *getUcmIdResult};

    // Create the implementation
    auto impl = std::make_unique<PackageManagerImpl>(  //
        configuration,
        // managers
        std::move(swclManager),
        std::move(swpManager),
        std::move(fsmManager),
        // executors
        std::move(executorOfActivate),
        std::move(executorOfCleanup),
        std::move(executorOfProcessSwPackage),
        std::move(executorOfRollback),
        std::move(executorOfVerify),
        // sm service
        std::move(smService)  //
    );

    for (const auto& swclPath : swclPaths) {
        const auto softwarePackage = impl->swpManager_->softwarePackageParser_->Parse(swclPath);
        if (!softwarePackage) {
            log_.LogError() << __func__ << "parsed no software package from" << swclPath;
            continue;
        }

        impl->SWCLManager_->AddSWCLChangeInfo(*softwarePackage);
        auto currentAction = ActionGenerator()(fs_,
            kInstallDirectory,
            softwarePackage->path_,
            softwarePackage->swpManifest_,
            HistoryType{0,
                softwarePackage->softwareCluster_.swclManifest_.shortName_,
                softwarePackage->softwareCluster_.swclManifest_.version_.ToString(),
                softwarePackage->swpManifest_.actionType_,
                ResultType::kActivated,
                0},
            0,  /// TODO: provide the value
            impl->SWCLManager_->processesListFile_,
            log_);
        {  // lock
            std::unique_lock<std::mutex> lock(impl->mutexForActions_);
            impl->actions_.emplace_back(std::move(currentAction));
        }  // unlock
    }

    // Connect a service with its implementation
    static_cast<PackageManager*>(service_.get())->SetImplementation(std::move(impl));

    // continue the life-cycle of the FSM if needed
    static_cast<PackageManager*>(service_.get())->impl_->VerifyIfNecessary();
    static_cast<PackageManager*>(service_.get())->impl_->RollbackIfNecessary();

    log_.LogInfo() << "Package Management service instance is created with id " << instanceIDs[0].ToString();
    return true;
}

void PackageManagementApplication::Run() const noexcept
{
    log_.LogInfo() << "Adaptive AUTOSAR Update And Configuration Management running";

    // start offering service here
    service_->OfferService();
    // report that execution state is running state
    ReportRunningState();

    WaitUntilTermination();
}

void PackageManagementApplication::OnTerminate() const noexcept
{
    log_.LogInfo() << "Adaptive AUTOSAR Update And Configuration Management terminating";
}

ara::core::Result<ara::core::String> PackageManagementApplication::GetUcmId(
    const ara::core::String& ManifestPath) const noexcept
{
    boost::property_tree::ptree machineManifestTree;
    // read the Machine Manifest file and store its data into a Ptree
    try {
        boost::property_tree::read_json(ManifestPath.c_str(), machineManifestTree);
    } catch (const boost::property_tree::file_parser_error& error) {
        const ara::core::String msg = "Error reading manifest from filesystem at " + ManifestPath + " :" + error.what();
        log_.LogError() << msg;
        return ara::core::Result<ara::core::String>::FromError(UcmErrc::kInvalidPackageManifest);
    }

    // scan the Ptree and find the value associated with the key "instance"
    const ara::core::String ucmIdString = machineManifestTree.get_optional<ara::core::String>("ucm.identifier").get();
    return ucmIdString;
}

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara
