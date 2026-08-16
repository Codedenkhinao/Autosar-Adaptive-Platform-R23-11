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

#include "ara/log/logger.h"
#include "ara/exec/execution_client.h"
#include "vehicle_package_management_application.h"
#include "vehicle_package_manager_impl.h"
#include "vehicle_package_manager.h"
#include "vehicle_package_parser.h"
#include "extraction/software_package_extractor.h"  // ara::ucm::SoftwarePackageExtractor
#include "extraction/lib_poco_zip_extractor.h"  // LibPocoZipExtractor
#include "transfer/map_of_serial_id_to_ptr.h"  // TransferIdToSoftwarePackageFactory
#include "find_service.h"
#include <csignal>
#include <cstdint>

#include "ara/vucm/vehiclepackagemanagement_skeleton.h"
#include "ara/vucm/vehicledriverapplicationinterface_skeleton.h"
#include "ara/vucm/vehiclestatemanagerinterface_skeleton.h"
#include "vehicle_state_manager_interface.h"
#include "vpm_internal_info.h"
namespace ara
{
namespace vucm
{
namespace vpkgmgr
{

const core::String kTemporaryDirectory{"/sysroot/var/lib/apd_ucm/swps/vpm"};
const ara::core::InstanceSpecifier VpmPortSpecifier{
    "vehicle_package_manager/vehicle_package_manager_root/VehiclePackageManagementPPort"};
const ara::core::InstanceSpecifier VdaPortSpecifier{
    "vehicle_package_manager/vehicle_package_manager_root/VehicleDriverApplicationInterfacePPort"};
const ara::core::InstanceSpecifier VsmPortSpecifier{
    "vehicle_package_manager/vehicle_package_manager_root/VehicleStateManagerInterfacePPort"};

VehiclePackageManagementApplication::VehiclePackageManagementApplication(bool itmMode)
    : itmMode_{itmMode}
{ }

// File descriptors for pipe ends
int VehiclePackageManagementApplication::selfpipe[2] = {0, 0};

// Atomic flag for exit after SIGTERM caught, ctor is constexpr
std::atomic_bool VehiclePackageManagementApplication::exit_requested_(false);

int VehiclePackageManagementApplication::Execute()
{
    if (Initialize()) {
        if (Run()) {
            if (Terminate()) {
                log_.LogInfo() << "application terminated successfully";
                return EXIT_SUCCESS;
            }
        }
    }

    log_.LogFatal() << "application failed to execute";
    return EXIT_FAILURE;
}

bool VehiclePackageManagementApplication::Initialize()
{
    if (!OnInitialize()) {
        return false;
    }

    // Creating a pipe
    if (pipe(selfpipe) == -1) {
        // Could not create a pipe for performing a classic self pipe trick
        log_.LogFatal() << "execution stopped. Unable to create a pipe";
        return false;
    }
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        log_.LogFatal() << "execution stopped. Unable to register signal handler";
        CloseSelfPipe();
        return false;
    }

    return true;
}

bool VehiclePackageManagementApplication::OnInitialize()
{

    const ara::com::InstanceIdentifierContainer VpmInstanceIDs
        = ara::com::runtime::ResolveInstanceIDs(VpmPortSpecifier);
    if (VpmInstanceIDs.empty()) {
        log_.LogFatal() << "no instanceIDs resolved from InstanceSpecifier" << VpmPortSpecifier;
        return false;
    }

    const ara::com::InstanceIdentifierContainer VdaInstanceIDs
        = ara::com::runtime::ResolveInstanceIDs(VdaPortSpecifier);
    if (VdaInstanceIDs.empty()) {
        log_.LogFatal() << "no instanceIDs resolved from InstanceSpecifier" << VdaPortSpecifier;
        return false;
    }

    const ara::com::InstanceIdentifierContainer VsmInstanceIDs
        = ara::com::runtime::ResolveInstanceIDs(VsmPortSpecifier);
    if (VsmInstanceIDs.empty()) {
        log_.LogFatal() << "no instanceIDs resolved from InstanceSpecifier" << VsmPortSpecifier;
        return false;
    }

    // std::uint16_t type is used as internal::ServiceInstanceId to create InstanceIdentifier
    // It is not currently possible to create InstanceIdentifier from string
    // This ServiceInstanceId is extracted from the generated Service Interface Manifest file

    // <SERVICE-INSTANCE-ID>909</SERVICE-INSTANCE-ID>
    ara::com::InstanceIdentifier VpmServiceInstanceId{"SOME/IP:909"};

    // <SERVICE-INSTANCE-ID>910</SERVICE-INSTANCE-ID>
    ara::com::InstanceIdentifier VdaServiceInstanceId{"SOME/IP:910"};

    // <SERVICE-INSTANCE-ID>911</SERVICE-INSTANCE-ID>
    ara::com::InstanceIdentifier VsmServiceInstanceId{"SOME/IP:911"};

    const VPMInternalInfo configuration;

    std::unique_ptr<VehiclePackageManagerImpl> vpmImpl = std::make_unique<VehiclePackageManagerImpl>(
        [&](CampaignStateType const& status) {
            if (VdaServiceProvided_) {
                VdaServiceProvided_->CampaignState.Update(status);
            }

            if (VsmServiceProvided_) {
                VsmServiceProvided_->CampaignState.Update(status);
            }
        },
        [&](TransferStateType const& status) {
            if (VpmServiceProvided_) {
                VpmServiceProvided_->TransferState.Update(status);
            }
        },
        [&](bool request) {
            if (VdaServiceProvided_) {
                VdaServiceProvided_->ApprovalRequired.Update(request);
            }
        },
        [&](const VehicleConditionCollectionType& newSafetyConditions) {
            if (VdaServiceProvided_) {
                VdaServiceProvided_->VehicleConditionCollection.Update(newSafetyConditions);
            }

            if (VpmServiceProvided_) {
                VpmServiceProvided_->VehicleConditionCollection.Update(newSafetyConditions);
            }

            if (VsmServiceProvided_) {
                VsmServiceProvided_->VehicleConditionCollection.Update(newSafetyConditions);
            }
        },
        std::make_unique<VehiclePackageParser>("", log_),
        fs_,
        std::make_unique<ara::ucm::libs::TransferIdToSoftwarePackageFactory>(),
        kTemporaryDirectory,
        "",
        log_,
        itmMode_,
        configuration);

    if (!vpmImpl) {
        log_.LogError() << "VPM implementation is not ready";
        return false;
    }

    VdaServiceProvided_ = std::make_unique<VehicleDriverApplicationInterface>(VdaInstanceIDs[0]);
    if (VdaServiceProvided_) {
        static_cast<VehicleDriverApplicationInterface*>(VdaServiceProvided_.get())->SetImplementation(vpmImpl.get());
    }

    VsmServiceProvided_ = std::make_unique<VehicleStateManagerInterface>(*(vpmImpl->fsm_), VsmInstanceIDs[0]);
    VpmServiceProvided_ = std::make_unique<VehiclePackageManager>(std::move(vpmImpl), VpmInstanceIDs[0]);

    log_.LogInfo() << "VehiclePackageManagement service instance is created";
    log_.LogDebug() << "VPM service instance id is" << VpmServiceInstanceId.ToString();
    log_.LogDebug() << "VDA service instance id is" << VdaServiceInstanceId.ToString();
    log_.LogDebug() << "VSM service instance id is" << VsmServiceInstanceId.ToString();

    return true;
}

bool VehiclePackageManagementApplication::Run() const
{
    if (!VpmServiceProvided_) {
        log_.LogError() << "Vehicle Package Manager service initialization failed!";
        return false;
    }

    if (!VdaServiceProvided_) {
        log_.LogError() << "Vehicle Driver Application service initialization failed!";
        return false;
    }

    if (!VsmServiceProvided_) {
        log_.LogError() << "Vehicle State Manager Interface service initialization failed!";
        return false;
    }

    // report that execution state is running state
    ReportRunningState();

    log_.LogInfo() << "Adaptive AUTOSAR UCM Master running";

    auto res = StartFindSubordinates(
        ara::core::InstanceSpecifier("vehicle_package_manager/vehicle_package_manager_root/PackageManagementRPort"));

    // start offering service here
    VpmServiceProvided_->OfferService();
    log_.LogInfo() << "VPM is offering service!";
    VdaServiceProvided_->OfferService();
    log_.LogInfo() << "VDA is offering service!";
    VsmServiceProvided_->OfferService();
    log_.LogInfo() << "VSM is offering service!";

    // offer the service until SIGTERM is called on VehiclePackageManagementApplication
    WaitUntilTermination();

    if (res) {
        StopFindSubordinates(*res);
    }

    return true;
}

void VehiclePackageManagementApplication::WaitUntilTermination() const
{
    // self pipe trick waiting
    while (!exit_requested_) {
        // reading from self pipe
        int buf;
        const auto ignored = read(selfpipe[pipeReadingEnd], &buf, sizeof(buf));
        static_cast<void>(ignored);
    }
}

bool VehiclePackageManagementApplication::Terminate() const
{
    CloseSelfPipe();
    log_.LogInfo() << "Adaptive AUTOSAR UCM Master terminating";
    return true;
}

void VehiclePackageManagementApplication::ReportRunningState() const
{
    ara::exec::ExecutionClient exec_client;
    // report that execution state is running state
    if (!exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning).HasValue()) {
        log_.LogError() << "failed to report ExecutionState::kRunning";
    } else {
        log_.LogInfo() << "reported ExecutionState::kRunning";
    }
}

void VehiclePackageManagementApplication::CloseSelfPipe() const
{
    close(selfpipe[pipeReadingEnd]);
    close(selfpipe[pipeWritingEnd]);
}

void VehiclePackageManagementApplication::SigTermHandler(int sig)
{
    if (sig == SIGTERM) {
        // set atomic exit flag
        exit_requested_ = true;
        // write to self pipe
        const auto ignored = write(selfpipe[pipeWritingEnd], "\0", 1);
        static_cast<void>(ignored);
    }
}

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara
