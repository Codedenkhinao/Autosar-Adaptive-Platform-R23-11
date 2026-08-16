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

#ifndef ARA_UCM_PKGMGR_SOFTWARE_PACKAGE_MANAGER_H
#define ARA_UCM_PKGMGR_SOFTWARE_PACKAGE_MANAGER_H

// ara
#include "ara/core/future.h"  // Future
#include "ara/core/vector.h"  // Vector
#include "ara/log/logger.h"  // ara::log::...
// storage
#include "storage/per_current_status_storage.h"
// ucm-libs
#include "extraction/software_package_extractor.h"
#include "parsing/version.h"  // Version
#include "storage/reversible_action.h"
#include "transfer/map_of_serial_id_to_ptr.h"  // cannot forward declare; TransferIdToSoftwarePackageFactory
// generated
#include "ara/ucm/packagemanagement_skeleton.h"  // skeleton::PackageManagementSkeleton

namespace ara
{
namespace ucm
{
namespace pkgmgr
{

using Skeleton = ara::ucm::skeleton::PackageManagementSkeleton;

using GetSwPackagesOutput = Skeleton::GetSwPackagesOutput;
using GetSwProcessProgressFuture = ara::core::Future<Skeleton::GetSwProcessProgressOutput>;
using TransferDataFuture = ara::core::Future<void>;
using TransferExitFuture = ara::core::Future<void>;
using TransferStartFuture = ara::core::Future<Skeleton::TransferStartOutput>;

class PackageManagerImpl;
class SoftwarePackageParser;
class CurrentStatusKvs;
class Filesystem;
struct SoftwarePackage;
class SoftwarePackageManager
{
public:
    SoftwarePackageManager(const core::StringView temporaryDirectory,
        std::unique_ptr<libs::SoftwarePackageExtractor> softwarePackageExtractor,
        std::unique_ptr<SoftwarePackageParser> softwarePackageParser,
        std::unique_ptr<libs::TransferIdToSoftwarePackageFactory> packagesData,
        libs::TransferStatusKvs kvs,
        CurrentStatusKvs currentStatusKVS,
        const libs::Filesystem& fs) noexcept;

    virtual ~SoftwarePackageManager() = default;

    // Transfer
    /// @uptrace{SWS_UCM_00214, b7c730c345ef2a7f72b642771adf6a3815d845ec}
    /// @uptrace{SWS_UCM_00215, 57472a243bd933f4608c2f6ac39c6e01fb6c2fd2}
    /// TODO: Currently only checks for streaming. Should check for processing as
    /// well AR-105304
    /// @uptrace{SWS_UCM_00216, 75244cce219ed374c442f0cab395b038923e2775}
    /// TODO: Implement defined order of checks AR-120246
    /// @uptrace{SWS_UCM_00283}
    virtual ara::core::Future<void> DeleteTransfer(const TransferIdType& id) noexcept;

    /// @uptrace{SWS_UCM_00203, 97dc91d4ebb23cf169763a389c0087e6256ba9ee}
    /// @uptrace{SWS_UCM_00204, 08962090cfedac9cd9c01413b5bd1be5b83a81f3}
    /// @uptrace{SWS_UCM_00205, 7c4e7add13799dae28ffa606c35a394a96fb1b47}
    /// NOTE: File size is allocated at TransferStart, so no check afterwards is required
    /// @uptrace{SWS_UCM_00206, a3faa177de7d9599d0f4bd089d647933d027d04b}
    /// @uptrace{SWS_UCM_00208, 51cf5bbff304b78fe02d3c8b289bdd776483c94a}
    /// @uptrace{SWS_UCM_00243, 3c0102ec8b5a5e0447e7b6c57dba603cdd523433}
    /// TODO: here, or in TransferExit
    /// @uptrace{SWS_UCM_00294}
    /// TODO: AR-115917
    /// @uptrace{SWS_VUCM_01020}
    /// TODO: Implement defined order of checks AR-120246
    /// @uptrace{SWS_UCM_00275}
    virtual TransferDataFuture TransferData(const TransferIdType& id,
        const ByteVectorType& data,
        const std::uint64_t& blockCounter) noexcept;
    /// where the error value is kProcessedSoftwarePackageInconsistent but it
    /// needs to be moved to TranferExit with the error value as
    /// PackageInconsistent.
    /// @uptrace{SWS_UCM_00092, 3ffbdc44a40cce47ad5db3e8b8428cd4bfd4453a}
    /// @uptrace{SWS_UCM_00098, 90daab0a614ce45eee3e7414b0a6ec20f16c4e6d}
    /// TODO: Implements-AR-116624
    /// @uptrace{SWS_UCM_00103, 973496ab86ae72c751c5168d45a8789016c0369b}
    /// @uptrace{SWS_UCM_00200, d8fd4a1b62ce900bb221858e480f9e1b26364568}
    /// @uptrace{SWS_UCM_00212, 356cf5915887d390cb8595a4a681d9eb583ffdfe}
    /// @uptrace{SWS_UCM_00213, e26d3aa108957889f091e00e559e58434a9ede94}
    /// @uptrace{SWS_UCM_CONSTR_00001, 3b1318b4db397366deb61cb5156617c4094fcfef}
    /// TODO: Implement defined order of checks AR-120246
    /// @uptrace{SWS_UCM_00276}
    virtual TransferExitFuture TransferExit(const TransferIdType& id) noexcept;
    virtual TransferStartFuture TransferStart(std::uint64_t size) noexcept;

    // Other
    /// @uptrace{SWS_UCM_00220, 6475a5352ddc8c77eece3852527189eef6a3b85d}
    virtual GetSwProcessProgressFuture GetSwProcessProgress(const TransferIdType& id) const noexcept;

    virtual ara::core::Future<GetSwPackagesOutput> GetSwPackages() const noexcept;

    /// @brief Creates an absolute file path that is used as the target extraction
    /// directory, by using the name of the archive as the name of the extraction
    /// folder.
    ///
    /// @param fullFilePath The absolute file path to the archive
    ///
    /// @return An absolute file path to a folder that is located in the same
    /// directory as the archive and has the same name as the archive (without the
    /// archive extension)
    virtual core::String GetExtractionTargetDirectory(const core::String& fullFilePath) const noexcept;

    virtual bool ThereAreNoProcessedPackages() const noexcept;

    virtual void SetStreaming(std::unique_ptr<ara::core::Promise<void>> streaming, TransferIdType streamingId) noexcept;

    // getter for testing/mocking. extract the member completely?
    virtual libs::TransferIdToSoftwarePackageFactory& getPackages() noexcept
    {
        return *packagesData_;
    }

    void CleanupAfterExtraction(const ara::core::String& idStr) const noexcept;

    PackageManagerImpl* owner_;

    /// @brief Encapsulates the parsing of a received archive into a software
    /// package object
    std::unique_ptr<SoftwarePackageParser> softwarePackageParser_;

private:
    /// @brief Task which will be executed on another thread if the transfer exit
    /// is successful
    /// @param[in] id the id of the transfer
    /// @param[in] promise it's future will be returned to the initial caller of
    /// the TransferExit function
    void TransferExitSuccessTask(const TransferIdType& id, ara::core::Promise<void> promise) noexcept;

    /// @brief Function which decompresses a software cluster package archive
    /// @param[in] packageFilename
    /// @param[in] extractionDirectory
    /// @param[in] id the id of the transfer
    /// @param[in] promise reference to the promise whose future will finally be
    /// returned to the caller of the TransferExit function
    bool DecompressSwcl(const ara::core::String& packageFilename,
        const core::String& extractionDirectory,
        const TransferIdType& id,
        ara::core::Promise<void>& promise) noexcept;

    /// @brief Function which parses a software cluster package located at
    /// extractionDirectory
    /// @param[in] extractionDirectory Where the decompressed software package is
    /// located
    /// @param[in] id the id of the transfer
    /// @param[out] swPackage the package which will be filled with the parsed
    /// data from the extracted software cluster
    /// @param[in] promise reference to the promise whose future will finally be
    /// returned to the caller of the TransferExit function
    ara::core::Result<SoftwarePackage> ParseSwPackage(const core::String& extractionDirectory,
        const TransferIdType& id,
        ara::core::Promise<void>& promise) noexcept;

    /// @brief Function which fills the software package info based on the action
    /// @param[in] action
    /// @param[out] info about the software package
    /// @param[out] consideredIds adds the current action id to the considered
    /// ones if not present already
    bool FillSwPackageInfo(ara::ucm::pkgmgr::ReversibleAction* const action,
        SwPackageInfoType& info,
        ara::core::Vector<TransferIdType>& consideredIds) const noexcept;

    /// @brief Check the packages and fill the software package info for the ones
    /// which are transfered but have no action yet
    /// @param[in] pair maps the transfer id to the specific software package data
    /// @param[out] info about the software package
    bool FillTransferredSwPackageInfo(const std::pair<TransferIdType, std::shared_ptr<libs::SoftwarePackageData>>& pair,
        SwPackageInfoType& info) const noexcept;

    const core::String temporaryDirectory_;

    /// @brief Implements extraction of the a software package
    std::unique_ptr<libs::SoftwarePackageExtractor> softwarePackageExtractor_;

    /// @brief Container with information about software packages at work
    std::unique_ptr<libs::TransferIdToSoftwarePackageFactory> packagesData_;

    libs::TransferStatusKvs kvs_;

    std::unique_ptr<ara::core::Promise<void>> streaming_;
    TransferIdType streamingId_;
    /// @brief Shared Handler for CurrentStatusKVS
    CurrentStatusKvs currentStatusKVS_;

    ara::core::String logPrefix_;

    /// @brief Cache for parse operations
    ara::core::Map<TransferIdType, std::unique_ptr<SoftwarePackage>> swpCache_;

    /// @brief Logger for logging errors
    ara::log::Logger& log_{
        ara::log::CreateLogger("SWPM", "SoftwarePackageManager context", ara::log::LogLevel::kVerbose)};

    const libs::Filesystem& fs_;

};  // namespace pkgmgr

}  // namespace pkgmgr
}  // namespace ucm
}  // namespace ara

#endif  // ARA_UCM_PKGMGR_SOFTWARE_PACKAGE_MANAGER_H
