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

#include "encrypted_file_stream_decorator.h"
#include "update_persistency.h"
#include "crc_file_stream_decorator.h"
#include "checksum_calculator.h"
#include "basic_file_stream.h"
#include "accessor_file_registry.h"
#include "read_write_accessor_impl.h"
#include "read_accessor_impl.h"
#include "file_redundancy.h"
#include "ara/per/fileaccess/per_managed_physical_file.h"
#include "ara/per/per_error_domain.h"
#include "ara/per/manifestaccess/manifest_helper.h"
#include "ara/per/file_storage.h"
#include "std_ios_base_adapter.h"
#include "ara/per/utility/logging.h"

#include "ara/core/instance_specifier.h"

#include <boost/filesystem.hpp>
#include <fstream>
#include <fcntl.h>  // for O_APPEND
#include <unistd.h>

namespace fs = boost::filesystem;
using boost::system::error_code;
using ara::core::String;
using ara::per::utility::logger;

namespace
{
uintmax_t getFreeSystemMemory()
{
    fs::space_info si = fs::space(".");
    return static_cast<std::intmax_t>(si.free);
}
}  // namespace

namespace ara
{
namespace per
{

// TODOAP: this invalid specifier is a workaround because empty path is not valid and will lead to crush
ManagedFile::ManagedFile()
    : specifier_("invalid")
{ }
ManagedFile::ManagedFile(ara::core::InstanceSpecifier specifier, ara::core::String fullFilePath)
    : specifier_(specifier)
    , fullFilePath_(fullFilePath)
{ }
ManagedFile::ManagedFile(const ManagedFile& other)
    : specifier_(other.specifier_)
    , fullFilePath_(other.fullFilePath_)
{ }

ManagedFile& ManagedFile::operator=(const ManagedFile& other)
{
    if (this != &other) {
        specifier_ = other.specifier_;
        fullFilePath_ = other.fullFilePath_;
    }

    return *this;
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
ara::core::Result<void> ManagedFile::Delete() noexcept
{
    if (IsReadOnly()) {
        logger().LogError() << "File <" << fullFilePath_ << "> is read only and will not be deleted";
        return ara::core::Result<void>::FromError(PerErrc::kIllegalWriteAccess);
    }

    if (!IsExist()) {
        logger().LogWarn() << "File <" << fullFilePath_ << "> does not exist";
        return {};
    }

    error_code error;
    if (!fs::remove(fullFilePath_.c_str(), error)) {
        logger().LogError() << "Deletion of file <" << fullFilePath_ << "> failed";
        return ara::core::Result<void>::FromError(PerErrc::kPhysicalStorageFailure);
    }

    // if file is crc protected -> remove .crc file
    if (ManifestHelper::UseCRCForPort(specifier_)) {
        fs::remove(utils::getCRCFileName(fullFilePath_).c_str(), error);
    }

    auto result = CheckMinimumQuotaStorage();
    if (!result) {
        return ara::core::Result<void>::FromError(result.Error());
    }

    return {};
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
std::uint64_t ManagedFile::Size() const noexcept
{
    std::uint64_t result = 0;

    error_code error;
    if (!fs::file_size(fullFilePath_.c_str(), error)) {
        return static_cast<std::uint64_t>(PerErrc::kPhysicalStorageFailure);
    }

    result += fs::file_size(fullFilePath_.c_str());

    // if file is crc protected -> count it
    if (ManifestHelper::UseCRCForPort(specifier_)) {
        if (fs::exists(utils::getCRCFileName(fullFilePath_).c_str())) {
            result += fs::file_size(utils::getCRCFileName(fullFilePath_).c_str());
        }
    }

    result += UpdatePer::BackupSize(specifier_);

    return result;
}

bool ManagedFile::IsReadOnly() const noexcept
{
    return ManifestHelper::IsPortReadOnly(specifier_);
}

bool ManagedFile::IsCrcProtected() const noexcept
{
    return ManifestHelper::UseCRCForPort(specifier_);
}

ara::core::String ManagedFile::GetCypherParameters() const noexcept
{
    return ManifestHelper::GetCypherParameters(specifier_);
}

bool ManagedFile::IsActive() const noexcept
{
    return IsFileNameLocked(fullFilePath_);
}

bool ManagedFile::IsEmpty() const noexcept
{
    if (!IsExist()) {
        return true;
    }

    return fs::file_size(fullFilePath_.c_str()) == 0;
}

ara::core::Result<std::unique_ptr<ReadAccessor>> ManagedFile::GetInputStream() const noexcept
{
    ara::core::Span<ara::core::Byte> nullbuffer;
    return GetInputStream(std::ios_base::in, nullbuffer);
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00539, 467ae6f67d07f955f46323e81168d29ca9885e00}
/// @uptrace{SWS_PER_00551, cc566a48ba563bf9079b6f1610fe09e9174f7280}
ara::core::Result<std::unique_ptr<ReadAccessor>> ManagedFile::GetInputStream(std::ios_base::openmode mode,
    ara::core::Span<ara::core::Byte> buffer) const noexcept
{
    using my_result_t = ara::core::Result<std::unique_ptr<ReadAccessor>>;

    if (!IsExist()) {
        logger().LogError() << "File <" << fullFilePath_ << "> does not exist";
        return my_result_t::FromError(ara::per::PerErrc::kFileNotFound);
    }

    if (IsCrcProtected() && !IsCrcFileExist()) {
        logger().LogError() << "File <" << fullFilePath_ << "> does not have a crc file";
        return my_result_t::FromError(ara::per::PerErrc::kIntegrityCorrupted);
    }

    auto streamRes = BasicFileStream::Create(fullFilePath_, mode, buffer);
    if (!streamRes) {
        logger().LogError() << "File stream for <" << fullFilePath_ << "> could not be created";
        return my_result_t::FromError(streamRes.Error());
    }
    auto stream = streamRes.Value();

    if (stream->fail()) {
        return my_result_t::FromError(PerErrc::kPhysicalStorageFailure);
    }

    if (GetCypherParameters() != "") {
        stream = std::make_shared<EncryptedFileStreamDecorator>(stream, GetCypherParameters());
    }

    if (IsCrcProtected()) {
        stream = std::make_shared<CrcFileStreamDecorator>(stream, utils::getCRCFileName(fullFilePath_));
    }

    // TODO AP: move is ready call inside init of ReadAccessor
    auto isReadyRes = stream->IsReady();
    if (!isReadyRes) {
        return my_result_t::FromError(isReadyRes.Error());
    }

    auto accessor = std::make_unique<ReadAccessorImpl>();
    auto initRes = accessor->Init(stream);
    if (!initRes) {
        return my_result_t::FromError(initRes.Error());
    }

    return my_result_t::FromValue(accessor.release());
}

ara::core::Result<std::unique_ptr<ReadWriteAccessor>> ManagedFile::GetOutputStream() noexcept
{
    ara::core::Span<ara::core::Byte> nullbuffer;
    return GetOutputStream(std::ios_base::out, nullbuffer);
}

/// @uptrace{SWS_PER_00536, 0b77703c82952288284ebe485fc989f647567f3a}
/// @uptrace{SWS_PER_00557, 37253a0f592ab9d2332c278fadeeff2edc8ecb72}
ara::core::Result<std::unique_ptr<ReadWriteAccessor>> ManagedFile::GetOutputStream(std::ios_base::openmode mode,
    ara::core::Span<ara::core::Byte> buffer) noexcept
{
    using my_result_t = ara::core::Result<std::unique_ptr<ReadWriteAccessor>>;
    if (IsReadOnly()) {
        logger().LogError() << "File <" << fullFilePath_ << "> is read only";
        return my_result_t::FromError(PerErrc::kIllegalWriteAccess);
    }

    auto streamRes = BasicFileStream::Create(fullFilePath_, mode, buffer);
    if (!streamRes) {
        logger().LogError() << "File stream for <" << fullFilePath_ << "> could not be created";
        return my_result_t::FromError(streamRes.Error());
    }
    auto stream = streamRes.Value();

    if (stream->fail()) {
        return my_result_t::FromError(PerErrc::kPhysicalStorageFailure);
    }

    // TODOAP uncomment when proper file stream decorators will be properly implemented

    if (GetCypherParameters() != "") {
        stream = std::make_shared<EncryptedFileStreamDecorator>(stream, GetCypherParameters());
    }

    if (IsCrcProtected()) {
        stream = std::make_shared<CrcFileStreamDecorator>(stream, utils::getCRCFileName(fullFilePath_));
    }

    // TODO AP: move is ready call inside init of ReadWriteAccessorImpl
    auto isReadyRes = stream->IsReady();
    if (!isReadyRes) {
        return my_result_t::FromError(isReadyRes.Error());
    }

    // If OpenMode is kAppend, set internal stream position to the end.
    if ((mode & helper::ios_base_adapter::ToOpenmode(OpenMode::kAppend))
        == helper::ios_base_adapter::ToOpenmode(OpenMode::kAppend)) {
        stream->seek(0, Origin::kEnd);
    }

    auto result = CheckMaximumQuotaStorage(buffer.size());
    if (!result) {
        return my_result_t::FromError(result.Error());
    }

    auto result_physicalstorage = CheckFreePhysicalStorage(buffer.size());
    if (!result_physicalstorage) {
        return my_result_t::FromError(result_physicalstorage.Error());
    }

    auto accessor = std::make_unique<ReadWriteAccessorImpl>();
    auto initRes = accessor->Init(stream, [&] { return UpdateRedundancyData(fullFilePath_); });
    if (!initRes) {
        return my_result_t::FromError(initRes.Error());
    }

    result = CheckMinimumQuotaStorage();
    if (!result) {
        return my_result_t::FromError(result.Error());
    }

    return my_result_t::FromValue(accessor.release());
}

/// @uptrace{SWS_PER_00321, 6df9b502bf910b0eba74047128e389e5450644c8}
/// @uptrace{SWS_PER_00543, 78504f95de1b941f6d749867811df0c20265a104}
ara::core::Result<void> ManagedFile::CheckMaximumQuotaStorage(std::uint32_t buffSize) noexcept
{
    auto maxSize = ManifestHelper::GetMaximumAllowedSize(specifier_);
    auto fileStorageSize = GetCurrentFileStorageSize(specifier_);
    if ((std::move(fileStorageSize).Value() + buffSize) > maxSize) {
        return ara::core::Result<void>::FromError(PerErrc::kQuotaExceeded);
    }
    return ara::core::Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00320, b99be3c9efe24ff6163bce052dd1b078d4cc9d03}
/// @uptrace{SWS_PER_00538, 1c1af7916e689918ffd80b62f11de415f08e407e}
ara::core::Result<void> ManagedFile::CheckMinimumQuotaStorage() noexcept
{
    auto path = ManifestHelper::GetPortPath(specifier_);

    if (path.Value().empty()) {
        return ara::core::Result<void>::FromError(PerErrc::kStorageNotFound);
    }

    auto minSize = ManifestHelper::GetMinimumSustainedSize(specifier_);
    auto folder = fs::weakly_canonical(fs::path(path.Value().c_str())).string();

    auto fileStorageSize = GetCurrentFileStorageSize(specifier_);
    if (std::move(fileStorageSize).Value() < minSize) {
        if (fs::is_directory(folder.c_str())) {
            fs::ofstream file(ara::core::String(folder + "/minsize.pad").c_str());
            file.close();
            fs::resize_file(ara::core::String(folder + "/minsize.pad").c_str(), minSize - fileStorageSize.Value());
        } else {
            fs::ofstream file(ara::core::String(fullFilePath_ + ".pad").c_str());
            file.close();
            fs::resize_file(ara::core::String(fullFilePath_ + ".pad").c_str(), minSize - fileStorageSize.Value());
        }
    } else {
        if (fs::exists(ara::core::String(folder + "/minsize.pad").c_str())) {
            fs::remove(ara::core::String(folder + "/minsize.pad").c_str());
        }
        if (fs::exists(ara::core::String(fullFilePath_ + ".pad").c_str())) {
            fs::remove(ara::core::String(fullFilePath_ + ".pad").c_str());
        }
    }
    return ara::core::Result<void>::FromValue();
}

/// @uptrace{SWS_PER_00544, bb0642dbc69504fb2f36bad62c7e865a24c2e13f}
ara::core::Result<void> ManagedFile::CheckFreePhysicalStorage(std::uint32_t buffSize) noexcept
{
    auto freeSize = getFreeSystemMemory();
    auto fileStorageSize = GetCurrentFileStorageSize(specifier_);
    if ((std::move(fileStorageSize).Value() + buffSize) > freeSize) {
        return ara::core::Result<void>::FromError(PerErrc::kOutOfStorageSpace);
    }
    return ara::core::Result<void>::FromValue();
}

ara::core::Result<std::unique_ptr<ReadWriteAccessor>> ManagedFile::GetOutputStreamInitData(std::ios_base::openmode mode,
    ara::core::Span<ara::core::Byte> buffer) noexcept
{
    using my_result_t = ara::core::Result<std::unique_ptr<ReadWriteAccessor>>;

    auto streamRes = BasicFileStream::Create(fullFilePath_, mode, buffer);
    if (!streamRes) {
        return my_result_t::FromError(streamRes.Error());
    }
    auto stream = streamRes.Value();

    // TODOAP uncomment when proper file stream decorators will be properly implemented

    if (GetCypherParameters() != "") {
        stream = std::make_shared<EncryptedFileStreamDecorator>(stream, GetCypherParameters());
    }

    if (IsCrcProtected()) {
        stream = std::make_shared<CrcFileStreamDecorator>(stream, utils::getCRCFileName(fullFilePath_));
    }

    // TODO AP: move is ready call inside init of ReadWriteAccessorImpl
    auto isReadyRes = stream->IsReady();
    if (!isReadyRes) {
        return my_result_t::FromError(isReadyRes.Error());
    }

    // If OpenMode is kAppend, set internal stream position to the end.
    if ((mode & helper::ios_base_adapter::ToOpenmode(OpenMode::kAppend))
        == helper::ios_base_adapter::ToOpenmode(OpenMode::kAppend)) {
        stream->seek(0, Origin::kEnd);
    }
    auto accessor = std::make_unique<ReadWriteAccessorImpl>();
    auto initRes = accessor->Init(stream, [&] { return UpdateRedundancyData(fullFilePath_); });
    if (!initRes) {
        return my_result_t::FromError(initRes.Error());
    }

    return my_result_t::FromValue(accessor.release());
}

ara::core::Result<void> ManagedFile::UpdateRedundancyData(ara::core::StringView fileName) noexcept
{
    const bool useRedundantCopies = ManifestHelper::UseRedundantCopiesForPort(specifier_);

    // the port is not redundant -> do nothing
    if (!useRedundantCopies) {
        return ara::core::Result<void>::FromValue();
    }
    // - if file has redundant copies -> create them
    auto result = utils::CreateNCopies(specifier_, fileName);
    if (!result) {
        return ara::core::Result<void>::FromError(result.Error());
    }

    return ara::core::Result<void>::FromValue();
}

bool ManagedFile::IsExist() const noexcept
{
    error_code error;
    auto info = fs::status(fullFilePath_.c_str(), error);
    return fs::exists(info) && fs::is_regular_file(info);
}

bool ManagedFile::IsCrcFileExist() const noexcept
{
    error_code error;
    auto info = fs::status(utils::getCRCFileName(fullFilePath_).c_str(), error);
    return fs::exists(info) && fs::is_regular_file(info);
}
}  // namespace per
}  // namespace ara
