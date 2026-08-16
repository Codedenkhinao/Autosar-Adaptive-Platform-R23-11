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

#ifndef ARA_PER_FILEACCESS_PER_MANAGED_PHYSICAL_FILE_H_
#define ARA_PER_FILEACCESS_PER_MANAGED_PHYSICAL_FILE_H_

#include "ara/per/read_accessor.h"
#include "ara/per/read_write_accessor.h"
#include "ara/per/unique_handle.h"

#include "ara/core/string.h"
#include "ara/core/vector.h"
#include "ara/core/string_view.h"
#include "ara/core/result.h"
#include "ara/core/instance_specifier.h"

#include <cstdint>
#include <fstream>

namespace ara
{
namespace per
{

class ManagedFile
{
public:
    /// @brief The constructor for ManagedFile with empty path shall not be used.
    ManagedFile();

    /// @brief The constructor for ManagedFile with instance specifier and full file path.
    ///
    /// @param specifier The Instance Specifier of the file
    /// @param fullFilePath The full path of the file
    ManagedFile(ara::core::InstanceSpecifier specifier, ara::core::String fullFilePath);

    /// @brief The copy constructor for ManagedFile.
    ///
    /// @param other The object that will be copied
    ManagedFile(const ManagedFile& other);

    /// @brief The copy assignment operator for ManagedFile.
    ///
    /// @param other The object that will be copied
    ManagedFile& operator=(const ManagedFile& other);

    /// @brief Return the full file path of the file.
    ///
    /// @returns Return a reference to a string object whose content
    /// contains the full file path
    const ara::core::String& GetPath() const noexcept
    {
        return fullFilePath_;
    }

    /// @brief Remove the file path and .crc file.
    ///
    /// @returns A Result of void. In case of an error, it contains any
    /// of the errors defined below, or a vendor specific error.
    ara::core::Result<void> Delete() noexcept;

    /// @brief Return the total of the file size, .crc file size
    ///
    /// @returns The total of the file size, .crc file size if the file is crc protected
    std::uint64_t Size() const noexcept;

    /// @brief Check if the file is read only.
    ///
    /// @returns true if the file is read only, false otherwise
    bool IsReadOnly() const noexcept;

    /// @brief Check if the file is Crc protected.
    ///
    /// @returns true if the file is Crc protected, false otherwise
    bool IsCrcProtected() const noexcept;

    /// @brief Get the Cypher paremeters.
    ///
    /// @returns A string object whose content is the Cypher parameters
    ara::core::String GetCypherParameters() const noexcept;

    /// @brief Check if the file is active.
    ///
    /// @returns true if the file is active, false otherwise
    bool IsActive() const noexcept;

    /// @brief Check if the file is empty.
    ///
    /// @returns true if the file is empty, false otherwise
    bool IsEmpty() const noexcept;

    // for reading
    // Can return PerErrc::kFileNotFound in case of file's absence
    /// @brief Create an input stream with default mode std::ios_base::in.
    ///
    /// @returns A Result, containing a unique_ptr to the ReadAccessor of the file
    ara::core::Result<std::unique_ptr<ReadAccessor>> GetInputStream() const noexcept;

    /// @brief Create an input stream with user provided mode.
    ///
    /// @param mode The mode, with which the file should be opened
    /// @param buffer Memory to be used for block-wise reading/writing
    /// @returns A Result, containing a unique_ptr to the ReadWriteAccessor of the file
    ara::core::Result<std::unique_ptr<ReadAccessor>> GetInputStream(std::ios_base::openmode mode,
        ara::core::Span<ara::core::Byte> buffer) const noexcept;

    // for writing
    /// @brief Create an output stream with default mode std::ios_base::out.
    ///
    /// @returns A Result, containing a unique_ptr to the ReadWriteAccessor of the file
    ara::core::Result<std::unique_ptr<ReadWriteAccessor>> GetOutputStream() noexcept;

    /// @brief Create an output stream with user provided mode.
    ///
    /// @param mode The mode, with which the file should be opened
    /// @param buffer Memory to be used for block-wise reading/writing
    /// @returns A Result, containing a unique_ptr to the ReadWriteAccessor of the file
    ara::core::Result<std::unique_ptr<ReadWriteAccessor>> GetOutputStream(std::ios_base::openmode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept;

    /// @brief Create an output stream with user provided mode and skip IsReadOnly() check.
    /// This method should only be used to write init data in read-only file.
    ///
    /// @param mode The mode, with which the file should be opened
    /// @param buffer Memory to be used for block-wise reading/writing
    /// @returns A Result, containing a unique_ptr to the ReadWriteAccessor of the file
    ara::core::Result<std::unique_ptr<ReadWriteAccessor>> GetOutputStreamInitData(std::ios_base::openmode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept;

    ara::core::Result<void> UpdateRedundancyData(ara::core::StringView fileName) noexcept;
    ara::core::Result<void> CheckMinimumQuotaStorage() noexcept;
    ara::core::Result<void> CheckMaximumQuotaStorage(std::uint32_t buffSize) noexcept;
    ara::core::Result<void> CheckFreePhysicalStorage(std::uint32_t buffSize) noexcept;

private:
    ara::core::InstanceSpecifier specifier_;
    ara::core::String fullFilePath_;

    /// @brief Check if the file exists.
    ///
    /// @returns true if the file exists, false otherwise
    bool IsExist() const noexcept;

    /// @brief Check if the crc file exists.
    ///
    /// @returns true if the crc file exists, false otherwise
    bool IsCrcFileExist() const noexcept;
};

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILEACCESS_PER_MANAGED_PHYSICAL_FILE_H_
