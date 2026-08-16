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

#ifndef ARA_UCM_PKGMGR_TEST_HELPER_H_
#define ARA_UCM_PKGMGR_TEST_HELPER_H_

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include <iostream>
#include <fstream>

#include "ara/core/vector.h"
#include "ara/core/string.h"

#include "boost/filesystem.hpp"
#include "boost/property_tree/ptree.hpp"

#include "extraction/filesystem.h"
#include "package_manager_impl/package_manager_impl.h"

#include "storage/filesystem_swcl_manager.h"  // FileSystemSWCLManager
#include "software_package_manager.h"  // SoftwarePackageManager

#include "transfer/software_package_data.h"
#include "transfer/per_transfer_status_storage.h"

#include "executors/executor_of_activate.h"
#include "executors/executor_of_cleanup.h"
#include "executors/executor_of_process_sw_package.h"
#include "executors/executor_of_rollback.h"
#include "executors/executor_of_verify.h"

#include "fsm/package_manager_ready_state.h"  // PackageManagerReadyState
#include "manifest_samples.h"

#include "test-helpers/test_helper.h"

#include "extraction/software_package_extractor.h"

#include "storage/reversible_action.h"
#include "storage/install_action.h"
#include "storage/json_helper.h"

#include "parsing/software_cluster_manifest_parser.h"
#include "parsing/software_package_parser.h"
#include "parsing/software_package.h"
#include "parsing/software_package_manifest.h"
#include "parsing/software_cluster_manifest.h"

#include "boost/property_tree/json_parser.hpp"
#include "boost/property_tree/ptree.hpp"

#include "test/unit_test/manifest_samples.h"
#include "ara/ucm/impl_type_actiontype.h"

#include "transfer/map_of_serial_id_to_ptr.h"  // cannot forward declare; TransferIdToSoftwarePackageFactory

namespace fs = boost::filesystem;

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

static const ara::core::String kTestPackageExtractionDir = libs::kTestWorkingDirUcm + "/swp1";

static constexpr uint64_t kTestOptPathSize = 12418;

inline boost::property_tree::ptree StringToPTree(const ara::core::String& data)
{
    boost::property_tree::ptree manifestTree;
    std::stringstream stream(data.c_str());
    boost::property_tree::read_json(stream, manifestTree);
    return manifestTree;
}

class SoftwarePackageExtractorMock : public libs::SoftwarePackageExtractor
{
public:
    SoftwarePackageExtractorMock()
    { }

    MOCK_METHOD(bool,
        Extract,
        (const ara::core::String& archivePath,
            const ara::core::String& extractionDirectory,
            const ara::core::String& id),
        (override));
    MOCK_METHOD(void, Cleanup, (const ara::core::String& id), (override));
};

struct JsonHelperMock : public JsonHelper
{
    MOCK_METHOD(bool,
        removeAllElementsStartingWithPrefix,
        (ara::core::String const& filenameFrom,
            ara::core::String const& filenameTo,
            ara::core::String const& prefixToRemove,
            ara::core::String const& logPrefix,
            ara::log::Logger& log),
        (override));

    MOCK_METHOD(bool,
        appendItemsToProcesses,
        (ara::core::String const& filenameFrom,
            ara::core::String const& filenameTo,
            ara::core::Vector<ara::core::String> const& itemsToAdd,
            ara::core::String const& logPrefix,
            ara::log::Logger& log),
        (override));
};

class ReversibleActionStub : public ReversibleAction
{
public:
    ReversibleActionStub(const libs::Filesystem& fs,
        ara::core::String& swclPath,
        std::unique_ptr<SoftwarePackage> package,
        ara::core::Result<void> result,
        ara::log::Logger& log) noexcept
        : ReversibleAction(fs,
            swclPath,
            package->path_,
            package->swpManifest_,
            GetHistoryType{0,
                package->softwareCluster_.swclManifest_.shortName_,
                package->softwareCluster_.swclManifest_.version_.ToString(),
                package->swpManifest_.actionType_,
                ResultType::kActivated,
                0},
            ara::core::String(""),
            0,
            ara::core::String(""),
            log,
            std::make_unique<JsonHelperMock>())
        , result_(result)
    {
        snapshot_.Time
            = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
                  .count();
    }

    MOCK_METHOD(ara::core::Result<void>, Execute, (const ara::core::Vector<SoftwareCluster>&), (noexcept));
    MOCK_METHOD(ara::core::Result<void>, RevertChanges, (), (noexcept));
    MOCK_METHOD(ara::core::Result<void>, CommitChanges, (), (noexcept));
    ara::core::Result<void> result_;
};

class SoftwareClusterMock : public SoftwareCluster
{
public:
    SoftwareClusterMock(const SoftwareClusterManifest swclManifest, ara::core::StringView manifestPath) noexcept
        : SoftwareCluster(swclManifest, manifestPath)
    { }
};

class SoftwarePackageMock : public SoftwarePackage
{
public:
    explicit SoftwarePackageMock(const SoftwarePackageManifest& manifest) noexcept
        : SoftwarePackage(manifest, "", softwareClster_)
    { }

    SoftwarePackageMock(const SoftwarePackageManifest& unused,
        const ara::core::String path,
        SoftwareCluster swcluster,
        bool isConsistent = true) noexcept
        : SoftwarePackage(unused, path, swcluster)
        , isConsistent_(isConsistent)
    { }

    bool CheckConsistency(const libs::Crypto&) const noexcept
    {
        return isConsistent_;
    }

private:
    bool isConsistent_{true};
    const SoftwareClusterManifest swclManifest_{"category",
        "changes",
        "license",
        libs::Version("0.5.0"),
        "the_swcl_name",
        "uuid",
        "uri",
        "vendorID",
        libs::Version("1.0.0"),
        "typeApproval",
        {"dependentSoftwareClusterA", "dependentSoftwareClusterB", "dependentSoftwareClusterC"},
        {"UpdatableApplicationFG"},
        {},
        "vendorSignature"};
    const SoftwareCluster softwareClster_{swclManifest_, ""};
};

class SoftwarePackageParserStub : public SoftwarePackageParser
{
public:
    explicit SoftwarePackageParserStub(const SoftwarePackageManifest& swPackageManifest)
        : swPackageManifest_(swPackageManifest)
    { }

    ara::core::Result<SoftwarePackage> Parse(const ara::core::String& extractionDirectory) const noexcept override
    {
        if (invalidManifest_) {
            return ara::core::Result<SoftwarePackage>::FromError(UcmErrorsErrc::kInvalidPackageManifest);
        }
        const ara::core::String swclManifestPath = extractionDirectory + "/SWCL_MANIFEST.json";

        const SoftwareCluster swCluster(swclManifest, swclManifestPath);

        if (inconsistent_) {
            return SoftwarePackageMock(swPackageManifest_, extractionDirectory, swCluster, false);
        } else
            return SoftwarePackage(swPackageManifest_, extractionDirectory, swCluster);
    }

    void SetInvalidManifestFlag(bool doesThrowInvalidManifestException)
    {
        invalidManifest_ = doesThrowInvalidManifestException;
    }

    void SetInconsistentPkg()
    {
        inconsistent_ = true;
    }

private:
    const SoftwareClusterManifest swclManifest{"category",
        "changes",
        "license",
        libs::Version("0.5.0"),
        "the_swcl_name",
        "uuid",
        "uri",
        "vendorID",
        libs::Version("1.0.0"),
        "typeApproval",
        {"dependentSoftwareClusterA", "dependentSoftwareClusterB", "dependentSoftwareClusterC"},
        {"UpdatableApplicationFG"},
        {},
        "vendorSignature"};
    SoftwarePackageManifest swPackageManifest_;
    bool invalidManifest_{false};
    bool inconsistent_{false};
};

class SoftwareClusterManifestParserMock : public ManifestParser<SoftwareClusterManifest>
{
public:
    MOCK_METHOD((ara::core::Result<SoftwareClusterManifest>),
        ParseFromFile,
        (const ara::core::String&, const libs::Filesystem& fs),
        (const, noexcept, override));
    MOCK_METHOD((ara::core::Result<SoftwareClusterManifest>),
        Parse,
        (const boost::property_tree::ptree&),
        (const, noexcept, override));
};

class SoftwarePackageManifestParserMock : public ManifestParser<SoftwarePackageManifest>
{
public:
    MOCK_METHOD((ara::core::Result<SoftwarePackageManifest>),
        ParseFromFile,
        (const ara::core::String&, const libs::Filesystem& fs),
        (const, noexcept, override));
    MOCK_METHOD((ara::core::Result<SoftwarePackageManifest>),
        Parse,
        (const boost::property_tree::ptree&),
        (const, noexcept, override));
};

class FileSystemSWCLManagerStub : public FileSystemSWCLManager
{
public:
    FileSystemSWCLManagerStub(const ara::core::String& rootDirectory,
        const libs::Filesystem& fs,
        const ManifestParser<SoftwareClusterManifest>& parser) noexcept
        : FileSystemSWCLManager(ara::core::String(libs::kTestWorkingDirUcm + "/HISTORYtest.json"),
            rootDirectory,
            libs::kTestTemporaryDir,
            ara::core::String(""),
            fs,
            parser)
    { }

    MOCK_METHOD((ara::core::Result<ara::core::Vector<SoftwareCluster>>),
        IndexActionsAndSWCLs,
        (),
        (const, noexcept, override));
    MOCK_METHOD(ara::core::Vector<core::String>, GetMissingDependencies, (), (const, noexcept, override));
    MOCK_METHOD(ara::core::Vector<SoftwareCluster>,
        GetSwclsWhichWillExistAfterActivation,
        (),
        (const, noexcept, override));
    MOCK_METHOD(ara::core::Vector<SoftwareCluster>,
        GetSwclsThatWillChangeAfterActivation,
        (),
        (const, noexcept, override));
    MOCK_METHOD(ara::core::Vector<SoftwarePackageManifest>,
        GetSWPKGManifestsForActivation,
        (),
        (const, noexcept, override));
    MOCK_METHOD(void, AddSWCLChangeInfo, (SoftwarePackage const& softwarePackage), (noexcept));
    MOCK_METHOD(void, ResetSWCLChangeInfo, (), (noexcept));
};

class SoftwarePackageManagerStub : public SoftwarePackageManager
{
public:
    explicit SoftwarePackageManagerStub(const libs::Filesystem& fs)
        : SoftwarePackageManager("", nullptr, nullptr, nullptr, libs::TransferStatusKvs(), CurrentStatusKvs(), fs)
    { }

    MOCK_METHOD(libs::TransferIdToSoftwarePackageFactory&, getPackages, (), (noexcept, override));
    MOCK_METHOD(ara::core::Future<void>, DeleteTransfer, (const TransferIdType& id), (noexcept, override));
    MOCK_METHOD(TransferDataFuture,
        TransferData,
        (const TransferIdType& id, const ByteVectorType& data, const std::uint64_t& blockCounter),
        (noexcept, override));
    MOCK_METHOD(TransferExitFuture, TransferExit, (const TransferIdType& id), (noexcept, override));
    MOCK_METHOD(TransferStartFuture, TransferStart, (std::uint64_t size), (noexcept, override));
    MOCK_METHOD(bool, ThereAreNoProcessedPackages, (), (const, noexcept, override));
    MOCK_METHOD(GetSwProcessProgressFuture,
        GetSwProcessProgress,
        (const TransferIdType& id),
        (const, noexcept, override));
    MOCK_METHOD(ara::core::Future<GetSwPackagesOutput>, GetSwPackages, (), (const, noexcept, override));
    MOCK_METHOD(core::String,
        GetExtractionTargetDirectory,
        (const core::String& fullFilePath),
        (const, noexcept, override));
};

using ::testing::_;
using ::testing::ByMove;
using ::testing::Eq;
using ::testing::Ne;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

class ExecutorOfActivateMock : public ExecutorOfActivate
{
public:
    MOCK_METHOD(ara::core::Future<void>,
        runInThread,
        (FsmManager&, std::unique_lock<std::mutex>),
        (const, noexcept, override));
};

class ExecutorOfCleanupMock : public ExecutorOfCleanup
{
public:
    MOCK_METHOD(ara::core::Future<void>,
        runInThread,
        (FsmManager&, std::unique_lock<std::mutex>),
        (const, noexcept, override));
};

class ExecutorOfProcessSwPackageMock : public ExecutorOfProcessSwPackage
{
public:
    MOCK_METHOD(ara::core::Future<void>,
        runInThread,
        (FsmManager&, TransferIdType const&, const UcmInternalInfo&, std::unique_lock<std::mutex>),
        (noexcept, override));
};

class ExecutorOfRollbackMock : public ExecutorOfRollback
{
public:
    MOCK_METHOD(void, runInThread, (FsmManager&, std::unique_lock<std::mutex>), (const, noexcept, override));
};

class ExecutorOfVerifyMock : public ExecutorOfVerify
{
public:
    MOCK_METHOD(void,
        runInThread,
        (std::unique_ptr<ara::core::Promise<void>>, FsmManager&, std::unique_lock<std::mutex>),
        (noexcept, override));
};

class UpdateRequestServiceMock : public UpdateRequestAdapter
{
public:
    bool Init() noexcept
    {
        return true;
    }
    MOCK_METHOD(ara::core::Future<void>, StartUpdateSession, (), (noexcept, override));
    MOCK_METHOD(void, StopUpdateSession, (), (noexcept, override));
    MOCK_METHOD(ara::core::Future<void>, ResetMachine, (), (noexcept, override));
    MOCK_METHOD(ara::core::Future<void>,
        PrepareUpdate,
        (const ara::core::Vector<ara::core::String>& FunctionGroupList),
        (noexcept, override));
    MOCK_METHOD(ara::core::Future<void>,
        VerifyUpdate,
        (const ara::core::Vector<ara::core::String>& FunctionGroupList),
        (noexcept, override));
    MOCK_METHOD(ara::core::Future<void>,
        PrepareRollback,
        (const ara::core::Vector<ara::core::String>& FunctionGroupList),
        (noexcept, override));
};

std::unique_ptr<SoftwarePackageManifest> createSwpManifest(const ActionType& actionType,
    ara::core::String activationAction,
    const ara::core::Map<ara::core::String, ara::core::String>& files,
    ara::core::String shortName);

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_TEST_HELPER_H_
