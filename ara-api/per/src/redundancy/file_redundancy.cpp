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

#include <string>

#include "file_redundancy.h"
#include "basic_file_stream.h"
#include "redundancy.h"

#include "ara/core/string.h"
#include "ara/core/instance_specifier.h"

#include <boost/filesystem.hpp>

#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/utility/logging.h"
#include "key_value_storage_impl.h"
#include "file_storage_impl.h"
#include "ara/per/utility/shared_objects_registry.h"

using ara::core::Result;
using ara::core::String;
using ara::core::StringView;
using ara::core::Vector;
using boost::system::error_code;
using ara::per::ManifestHelper;
using ara::per::utility::logger;

constexpr auto kBufferSize = 1024;
constexpr auto kRedundantFileSuffix = ".copy";
constexpr auto kPadFileSuffix = ".pad";

namespace fs = boost::filesystem;

namespace ara
{
namespace per
{

utility::SharedObjectsRegistry<FileStorageImpl, FileStorage>& g_factoriesRegistry();
utility::SharedObjectsRegistry<KeyValueStorageImpl, KeyValueStorage>& g_kvsRegistry();

namespace utils
{
ara::core::Result<void> CreateNCopies(const ara::core::InstanceSpecifier& storage, ara::core::StringView filename)
{
    // Get number of copies to store
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(storage);

    // Create N copies of the file
    for (std::size_t i = 0; i < nValue; i++) {
        auto destfilename = String(filename) + std::to_string(i) + kRedundantFileSuffix;
        fs::copy_file(String(filename).c_str(), String(destfilename).c_str(), fs::copy_option::overwrite_if_exists);
    }
    return ara::core::Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00481, ff05423c6e607b8be4927f29564e22dfe7e4c1a2}
/// @uptrace{SWS_PER_00482, beb18abc0b7b3a2dfb14f805e2402fea007a2ebc}
/// @uptrace{SWS_PER_00483, b53bb5a04c4baf1b1465e8997dbe2351ef1c87a0}
/// @uptrace{SWS_PER_00484, f56e340016f2cc6ee3eb5ee9f61e5fc6cc283f87}
ara::core::Result<std::uint32_t> CheckMOutOfNCopies(const ara::core::InstanceSpecifier& storage,
    ara::core::StringView filename)
{
    const bool useRedundantCopies = ManifestHelper::UseRedundantCopiesForPort(storage);

    // the port is not redundant -> do nothing
    if (!useRedundantCopies) {
        return Result<std::uint32_t>::FromValue();
    }

    // Get M and N Values from manifest
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(storage);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(storage);
    ara::core::Vector<ara::core::String> reportedElements;
    ara::core::Vector<std::uint8_t> reportedInstances;

    for (std::size_t i = 0; i < nValue; i++) {
        auto filename_compare = String(filename) + std::to_string(i) + kRedundantFileSuffix;
        if (fs::exists(String(filename_compare).c_str())) {
            std::size_t files_equal = 0;
            for (std::size_t j = 0; (j < nValue) && (files_equal < mValue); j++) {
                if (j == i) {
                    files_equal++;
                    continue;
                }
                auto compare_valid = true;
                auto file_redundant = String(filename) + std::to_string(j) + kRedundantFileSuffix;
                if (fs::exists(String(file_redundant).c_str())) {
                    BasicFileStream file(filename_compare, std::ios_base::in | std::ios_base::binary);
                    BasicFileStream file_redundant_copy(file_redundant, std::ios_base::in | std::ios_base::binary);
                    if (!file.bad() && !file_redundant_copy.bad()) {

                        do {
                            if (compare_valid) {
                                char buffer[kBufferSize] = {};
                                char buffer_redundant_copy[kBufferSize] = {};
                                file.read(buffer, kBufferSize);
                                file_redundant_copy.read(buffer_redundant_copy, kBufferSize);

                                if (std::memcmp(buffer, buffer_redundant_copy, kBufferSize) != 0) {
                                    compare_valid = false;
                                    reportedInstances.push_back(i);
                                    break;
                                }
                            }
                        } while (file.good() || file_redundant_copy.good());

                        if (compare_valid)
                            files_equal++;
                    }
                }
            }

            if (files_equal >= mValue) {
                if (files_equal < nValue) {
                    if (g_factoriesRegistry().filestorage_instances_.find(storage)
                        != g_factoriesRegistry().filestorage_instances_.end()) {
                        Redundancy::InvokeRecoveryCallback(
                            storage, RecoveryReportKind::kFileStorageRecovered, reportedElements, reportedInstances);
                    } else {
                        Redundancy::InvokeRecoveryCallback(storage,
                            RecoveryReportKind::kKeyValueStorageRecovered,
                            reportedElements,
                            reportedInstances);
                    }
                }
                return ara::core::Result<std::uint32_t>::FromValue(i);
            } else {
                reportedInstances.push_back(i);
            }
        } else {
            reportedInstances.push_back(i);
        }
    }
    logger().LogError() << "M out of N check failed for file <" << filename << ">.";
    if (g_factoriesRegistry().filestorage_instances_.find(storage)
        != g_factoriesRegistry().filestorage_instances_.end()) {
        Redundancy::InvokeRecoveryCallback(
            storage, RecoveryReportKind::kFileStorageRecoveryFailed, reportedElements, reportedInstances);
    } else {
        Redundancy::InvokeRecoveryCallback(
            storage, RecoveryReportKind::kKeyValueStorageRecoveryFailed, reportedElements, reportedInstances);
    }
    return Result<std::uint32_t>::FromError(PerErrc::kValidationFailed);
}

ara::core::Vector<std::int32_t> CountEqualRedundantFiles(const ara::core::InstanceSpecifier& storage,
    ara::core::StringView filename)
{
    // Get M and N Values from manifest
    std::size_t const mValue = ManifestHelper::GetMinimumNumberOfValidRedundantDatabases(storage);
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(storage);

    ara::core::Vector<std::int32_t> equalCopies(nValue);

    for (std::size_t i = 0; i < nValue; i++) {
        auto filename_compare = String(filename) + std::to_string(i) + kRedundantFileSuffix;
        if (fs::exists(String(filename_compare).c_str())) {
            std::size_t files_equal = 0;
            for (std::size_t j = 0; (j < nValue) && (files_equal < mValue); j++) {
                if (j == i) {
                    files_equal++;
                    continue;
                }
                auto file_redundant = String(filename) + std::to_string(j) + kRedundantFileSuffix;
                if (fs::exists(String(file_redundant).c_str())) {
                    BasicFileStream file(filename_compare, std::ios_base::in | std::ios_base::binary);
                    BasicFileStream file_redundant_copy(file_redundant, std::ios_base::in | std::ios_base::binary);
                    if (!file.bad() && !file_redundant_copy.bad()) {
                        auto compare_valid = true;
                        do {
                            if (compare_valid) {
                                char buffer[kBufferSize] = {};
                                char buffer_redundant_copy[kBufferSize] = {};
                                file.read(buffer, kBufferSize);
                                file_redundant_copy.read(buffer_redundant_copy, kBufferSize);

                                if (std::memcmp(buffer, buffer_redundant_copy, kBufferSize) != 0) {
                                    compare_valid = false;
                                    break;
                                }
                            }
                        } while (file.good() || file_redundant_copy.good());

                        if (compare_valid)
                            files_equal++;
                    }
                }
            }
            equalCopies.at(i) = files_equal;
        }
    }
    return equalCopies;
}

bool isRedundantFileName(StringView filename)
{
    const auto kSuffixSize = std::strlen(kRedundantFileSuffix);
    return filename.size() < kSuffixSize ? false
                                         : filename.substr(filename.size() - kSuffixSize) == kRedundantFileSuffix;
}

bool isPadFileName(StringView filename)
{
    const auto kSuffixSize = std::strlen(kPadFileSuffix);
    return filename.size() < kSuffixSize ? false : filename.substr(filename.size() - kSuffixSize) == kPadFileSuffix;
}

Result<Vector<String>> getRedundantFilesName(const ara::core::InstanceSpecifier& storage, StringView filename)
{

    using my_result_t = Result<Vector<String>>;
    Vector<String> listOfFiles;
    std::size_t const nValue = ManifestHelper::GetRedundantCopiesCount(storage);

    for (std::size_t i = 0; i < nValue; i++) {
        auto redundantfilename = String(filename) + std::to_string(i) + kRedundantFileSuffix;
        listOfFiles.push_back(redundantfilename);
    }

    return my_result_t::FromValue(listOfFiles);
}

}  // namespace utils
}  // namespace per
}  // namespace ara
