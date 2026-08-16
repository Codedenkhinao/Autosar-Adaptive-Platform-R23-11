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

#ifndef ARA_PER_FILE_STORAGE_H_
#define ARA_PER_FILE_STORAGE_H_

#include "ara/core/result.h"
#include "ara/core/string_view.h"
#include "ara/core/instance_specifier.h"
#include "ara/core/string.h"

#include "ara/per/per_error_domain.h"
#include "ara/per/read_write_accessor.h"
#include "ara/per/shared_handle.h"
#include "ara/per/unique_handle.h"

///
/// @uptrace{SWS_PER_00002, fb49f277ba9a813303ba248e2a7970b903647cd7}
namespace ara
{
namespace per
{

/// @brief This enumeration defines how a file shall be opened. The values can be combined (using | and |=) as long
/// as they do not contradict each other.
///
/// @uptrace{SWS_PER_00147, 4b4fe61ccbc2e89c97c74805cf304f0ad61c69ce}
enum class OpenMode : uint32_t
{
    kAtTheBeginning = 1 << 0,  // Sets the seek pointer to the beginning of the file when the file is opened. This
                               // mode cannot be combined with kAtTheEnd.
    kAtTheEnd = 1 << 1,  // Sets the seek pointer to the end of the file when the file is opened. This mode cannot
                         // be combined with kAtTheBeginning or kTruncate.
    kTruncate
    = 1 << 2,  // Removes existing content when the file is opened. This mode cannot be combined with kAtTheEnd.
    kAppend = 1 << 3,  // Append to the end. Always seeks to the end of the file before writing.
    kText = 1 << 4,  // Opens the file as text. The encoding is specified during design time for the whole file
                     // storage by PersistencyFileProxyInterface.encoding.
    kBinary = 1 << 5  // Opens the file as binary. If not set, the file will be opened as configured by
                      // PersistencyFileProxyInterface.category or, if that is not configured, as text.
};

/// @brief This enumeration describes how and when a file was created.
///
/// @uptrace{SWS_PER_00435, f65703a37f24b9e3eb2407a9c237d5da02dcae3d}
enum class FileCreationState : uint32_t
{
    kCreatedDuringInstallion = 1,  // The file was created by Persistency after
    // installation of the application or after ResetPersistency.
    kCreatedDuringUpdate = 2,  // The file was created by Persistency during an update.
    kCreatedDuringReset = 3,  // The file was re-created due to a call to ResetFile or ResetAllFiles.
    kCreatedDuringRecovery = 4,  // The file was re-created by Persistency after a corruption was detected.
    kCreatedByApplication = 5  // The file was created by the application.
};

/// @brief This enumeration describes how and when a file was last modified.
///
/// @uptrace{SWS_PER_00436, c8e7408c237a18522eca796eff2edec3c2d4434b}
enum class FileModificationState : uint32_t
{
    kModifiedDuringUpdate = 2,  // The file was last modified by Persistency during an update.
    kModifiedDuringReset = 3,  // The file was last modified by Persistency due to a call to ResetFile or ResetAllFiles.
    kModifiedDuringRecovery = 4,  // The file was last modified by Persistency after a corruption was detected.
    kModifiedByApplication = 5  // The file was last modified by the application.
};

/// @brief Merges two OpenMode modifiers into one.
///
/// @uptrace{SWS_PER_00144, e82af1ab4eb525293c7c7fb8cb714ec1ae316ac3}
/// @uptrace{SWS_PER_00514, 480dad4dbb6b4dff6afaf0b35d0b8863970a9c58}
/// @threadsafety{re-entrant}
/// @param[in] left First OpenMode modifiers.
/// @param[in] right Second OpenMode modifiers.
/// @returns returns Merged OpenMode modifiers.
constexpr OpenMode operator|(OpenMode left, OpenMode right) noexcept;

/// @brief Merges an OpenMode modifier into this OpenMode.
///
/// @uptrace{SWS_PER_00434, f7058c757c269e9a4e36c7a6cd47b4dcc19d99d8}
/// @uptrace{SWS_PER_00514, 480dad4dbb6b4dff6afaf0b35d0b8863970a9c58}
/// @threadsafety{re-entrant}
/// @param[in] left Left OpenMode modifiers.
/// @param[in] right Right OpenMode modifiers.
/// @returns returns The modified OpenMode.
OpenMode& operator|=(OpenMode& left, OpenMode& right) noexcept;

/// @brief Intersect two OpenMode modifiers into one.
///
/// @threadsafety{no}
/// @param[in] left First OpenMode modifiers.
/// @param[in] right Second OpenMode modifiers,
/// @returns returns Intersected OpenMode modifiers.
inline OpenMode operator&(OpenMode left, OpenMode right) noexcept
{
    return ara::per::OpenMode(static_cast<std::uint32_t>(left) & static_cast<std::uint32_t>(right));
}

/// @brief This structure contains additional information on a file returned by GetFileInfo.
///
/// @uptrace{SWS_PER_00437, 14c1695caf981b009ba263430d63233088fc10fc}
/// @uptrace{SWS_PER_00441, 528547d0d9f6fc0b19df3b8f9f5e0a3d6d1e59af}
/// @uptrace{SWS_PER_00442, cb74892ad241fef5cd4b932e52fa9272443a9b0e}
/// @uptrace{SWS_PER_00443, dd37bda0f39d3eeadf4677195795905167a0507c}
/// @uptrace{SWS_PER_00444, 3f77b842dbe1358af1a0e3fc1574d023f8879d92}
/// @uptrace{SWS_PER_00445, 774dc5da716fef155b08100057f0dfa66e21fb9d}
/// @uptrace{SWS_PER_00458, adfd267c1a473655ac2d06642d5aec686aec5ed4}

struct FileInfo
{
    std::uint64_t creationTime = 0;
    std::uint64_t modificationTime = 0;
    std::uint64_t accessTime = 0;
    FileCreationState fileCreationState;
    FileModificationState fileModificationState;
};

/// @brief The File Storage contains a set of files identified by their names.
///
/// @uptrace{SWS_PER_00340, 0000000000000000000000000000000000000000}
class FileStorage
{
public:
    /// @brief Constructor for FileStorage.
    ///
    /// @uptrace{SWS_PER_00460, 0000000000000000000000000000000000000000}
    FileStorage() = default;

    /// @brief Move constructor for FileStorage.
    ///
    /// @uptrace{SWS_PER_00326, 7a8aca806e5913d4cb05c62c7d592b25e317b8e4}
    /// @threadsafety{no}
    /// @param[in] fp The FileStorage object to be moved.
    FileStorage(FileStorage&& fp) noexcept = delete;

    /// @brief Move assignment operator for FileStorage.
    ///
    /// @uptrace{SWS_PER_00327, d935dc5360c46e20644c88eebf6e1bf79e638367}
    /// @threadsafety{no}
    /// @param[in] fp The FileStorage object to be moved.
    /// @returns The moved FileStorage object.
    FileStorage& operator=(FileStorage&& fp) & noexcept = delete;

    /// @brief The copy constructor for FileStorage shall not be used.
    ///
    /// @uptrace{SWS_PER_00328, 780cfa5a54b10fdad7e5bad1569218afc6155bba}
    /// @threadsafety{no}
    FileStorage(const FileStorage&) = delete;

    /// @brief The copy assignment operator for FileStorage shall not be used.
    ///
    /// @uptrace{SWS_PER_00329, da4fffc0ad2532daf6460ad7f0b327cebfeb6e48}
    /// @threadsafety{no}
    FileStorage& operator=(const FileStorage&) = delete;

    /// @brief Destructor for FileStorage.
    ///
    /// @uptrace{SWS_PER_00330, 22d5484529dcb85d5964bf14222fd11e132a5812}
    /// @threadsafety{no}
    virtual ~FileStorage() noexcept = default;

    /// @brief Returns a list of available files within this file storage.
    ///
    /// @uptrace{SWS_PER_00110, a62c3416e44c9d6c522272780dedf02f87e0803e}
    /// @uptrace{SWS_PER_00509, 77caa85969cff5ad1b81dd03586401c5ed297e27}
    /// @threadsafety{re-entrant}
    /// @returns A Result, containing a list of availables files,
    /// or one of the errors defined for Persistency in PerErrc.
    virtual ara::core::Result<ara::core::Vector<ara::core::String>> GetAllFileNames() const noexcept = 0;

    /// @brief Recovers a file of this File Storage.
    ///
    /// @uptrace{SWS_PER_00337, 19fe60fb9992d29e37ae99a0138cef5643a257c0}
    /// @uptrace{SWS_PER_00455, 90b12e036fb589ee7fc15cf5269c94c003fdf295}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName The identifier of the file.
    /// @returns A Result of void
    virtual ara::core::Result<void> RecoverFile(ara::core::StringView fileName) noexcept = 0;

    /// @brief Resets a file to its initial content in manifest.
    ///
    /// @uptrace{SWS_PER_00338, fb47d62fa07a200033088d1f75f692ae7a836686}
    /// @uptrace{SWS_PER_00479, 1db338b81ffe493767171988777bacb0608936ea}
    /// @threadsafety{no}
    /// @param[in] key The identifier of the file.
    /// @returns The success of the operation.
    virtual ara::core::Result<void> ResetFile(ara::core::StringView key) noexcept = 0;

    /// @brief Deletes a file from this proxy.
    ///
    /// @uptrace{SWS_PER_00111, 67ac4c52bab1879a3035cc06c1b718dbef811db1}
    /// @uptrace{SWS_PER_00510, 5991835806035d876ee8f1b68d039fd7a0e41452}
    /// @uptrace{SWS_PER_00511, 092667e1b25ba39517f24be1a60a76e7c584d187}
    /// @threadsafety{no}
    /// @param[in] key The identifier of the file.
    /// @returns The success of the operation.
    virtual ara::core::Result<void> DeleteFile(ara::core::StringView key) noexcept = 0;

    /// @brief Queries if a file is available in this file storage.
    ///
    /// @uptrace{SWS_PER_00112, 21af1ee29f43b25471801ce5c6d8932df1075470}
    /// @uptrace{SWS_PER_00508, b21c16c82ff60b8628f75d2e39184e303c09ef7a}
    /// @threadsafety{re-entrant}
    /// @param[in] file Identifier of the file.
    /// @returns A Result, containing true if the file exists or false if it does not,
    /// or one of the errors defined for Persistency in PerErrc.
    virtual ara::core::Result<bool> FileExists(ara::core::StringView file) const noexcept = 0;

    /// @brief Returns the space in bytes currently occupied by a file of this File Storage.
    ///
    /// @uptrace{SWS_PER_00407, f547d8f8b364ea1bcf68165587b78eb1fd093bb8}
    /// @threadsafety{re-entrant}
    /// @param[in] Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @returns Returns the space in bytes currently occupied by the content of a file of this File Storage.
    virtual ara::core::Result<std::uint64_t> GetCurrentFileSize(ara::core::StringView fileName) const noexcept = 0;

    /// @brief Opens a file of this File Storage for reading and writing with a user provided buffer.
    ///
    /// @uptrace{SWS_PER_00429, 125439cb6578e427ca46d06f0ca867db535f588e}
    /// @uptrace{SWS_PER_00513, 19f07795a9a808a5c6050044fc8ba4dcf789203f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @param[in] mode Mode with which the file shall be opened.
    /// @param[in] buffer Memory to be used for block-wise reading/writing.
    /// @returns A Result containing a UniqueHandle for the file.
    virtual ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileReadWrite(ara::core::StringView fileName,
        OpenMode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept = 0;

    /// @brief Opens a file of this File Storage for reading and writing with a defined mode.
    ///
    /// @uptrace{SWS_PER_00113, e5a16094b57b8f656e173f842e284b4ad6882a0e}
    /// @uptrace{SWS_PER_00513, 19f07795a9a808a5c6050044fc8ba4dcf789203f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @param[in] mode Mode with which the file shall be opened.
    /// @returns A Result, containing a UniqueHandle, or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileReadWrite(ara::core::StringView fileName,
        OpenMode mode) noexcept
    {
        ara::core::Span<ara::core::Byte> nullbuffer;
        return OpenFileReadWrite(fileName, mode, nullbuffer);
    }

    /// @brief Opens a file of the file storage for reading and writing.
    ///
    /// @uptrace{SWS_PER_00375, 2ba8735ff4b4bf13953f9285aa32aa0e304d0e7f}
    /// @uptrace{SWS_PER_00513, 19f07795a9a808a5c6050044fc8ba4dcf789203f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @returns A Result, containing a UniqueHandle, or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileReadWrite(ara::core::StringView fileName) noexcept
    {
        return OpenFileReadWrite(fileName, OpenMode::kAtTheBeginning);
    }

    /// @brief Opens a file of this File Storage for reading with a user provided buffer.
    ///
    /// @uptrace{SWS_PER_00430, a43435fbd0e5867e3ff9f21aef09f0780c3db04c}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @param[in] mode Mode with which the file shall be opened.
    /// @param[in] buffer Memory to be used for block-wise reading.
    /// @returns A Result containing a UniqueHandle for the file.
    virtual ara::core::Result<UniqueHandle<ReadAccessor>> OpenFileReadOnly(ara::core::StringView fileName,
        OpenMode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept = 0;

    /// @brief Opens a file of this File Storage for reading with a defined mode.
    ///
    /// @uptrace{SWS_PER_00114, 50648d05eadfe5ebf49b40ef20e2c12dc54c94d8}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @param[in] mode Mode with which the file shall be opened.
    /// @returns A Result, containing a UniqueHandle, or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<UniqueHandle<ReadAccessor>> OpenFileReadOnly(ara::core::StringView fileName,
        OpenMode mode) noexcept
    {
        ara::core::Span<ara::core::Byte> nullbuffer;
        return OpenFileReadOnly(fileName, mode, nullbuffer);
    }

    /// @brief Opens a file of the file storage for reading.
    ///
    /// @uptrace{SWS_PER_00376, 3b629901b9c59809dd9785cf1ffedee1c1d85115}
    /// @uptrace{SWS_PER_00512, 64210d6bfd4378ceb7a3e37262887a7bc1ca9e3f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @returns A Result, containing a UniqueHandle, or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<UniqueHandle<ReadAccessor>> OpenFileReadOnly(ara::core::StringView fileName) noexcept
    {
        return OpenFileReadOnly(fileName, OpenMode::kAtTheBeginning);
    }

    /// @brief Opens a file of this File Storage for writing with a user provided buffer.
    ///
    /// @uptrace{SWS_PER_00431, 671825cd19e5d43e3ea6f85d0dd7f6cce5054487}
    /// @uptrace{SWS_PER_00513, 19f07795a9a808a5c6050044fc8ba4dcf789203f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @param[in] mode Mode with which the file shall be opened.
    /// @param[in] buffer Memory to be used for block-wise writing.
    /// @returns A Result containing a UniqueHandle for the file.
    virtual ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileWriteOnly(ara::core::StringView fileName,
        OpenMode mode,
        ara::core::Span<ara::core::Byte> buffer) noexcept = 0;

    /// @brief Opens a file of this File Storage for writing with a defined mode.
    ///
    /// @uptrace{SWS_PER_00115, eeeed3f09440cfcfe317e331444b138274aafa90}
    /// @uptrace{SWS_PER_00513, 19f07795a9a808a5c6050044fc8ba4dcf789203f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @param[in] mode Mode with which the file shall be opened.
    /// @returns A Result, containing a UniqueHandle, or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileWriteOnly(ara::core::StringView fileName,
        OpenMode mode) noexcept
    {
        ara::core::Span<ara::core::Byte> nullbuffer;
        return OpenFileWriteOnly(fileName, mode, nullbuffer);
    }

    /// @brief Opens a file of the file storage for writing.
    ///
    /// @uptrace{SWS_PER_00377, be6b49644094d9be9b5c367919a1f413eec6a621}
    /// @uptrace{SWS_PER_00513, 19f07795a9a808a5c6050044fc8ba4dcf789203f}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @returns A Result, containing a UniqueHandle, or one of the errors defined for Persistency in PerErrc.
    ara::core::Result<UniqueHandle<ReadWriteAccessor>> OpenFileWriteOnly(ara::core::StringView fileName) noexcept
    {
        return OpenFileWriteOnly(fileName, OpenMode::kTruncate);
    }

    /// @brief Returns additional information on a file of this File Storage
    ///
    /// @uptrace{SWS_PER_00438, ba48140952096aa5475dd8cd8751bc1fd444d478}
    /// @threadsafety{re-entrant}
    /// @param[in] fileName Name of the file. May correspond to the PersistencyFile.fileName of a configured file.
    /// @returns A Result containing a FileInfo struct. In case of an error, it contains any of the errors defined
    /// below, or a vendor specific error.
    virtual ara::core::Result<FileInfo> GetFileInfo(ara::core::StringView fileName) const noexcept = 0;
};

/// @brief Opens a file storage.
///
/// @uptrace{SWS_PER_00116, ef6625de683ef45a2eb72d6a742800c2bc8b9efa}
/// @uptrace{SWS_PER_00507, 6a529547166610d303371b4c5fffd5e628f9d3b1}
/// @threadsafety{re-entrant}
/// @param[in] proxy Identifier of the file proxy.
/// @returns A Result, containing a SharedHandle, or one of the errors defined for Persistency in PerErrc.
ara::core::Result<SharedHandle<FileStorage>> OpenFileStorage(const ara::core::InstanceSpecifier& port) noexcept;

/// @brief Returns the space in bytes currently occupied by a File Storage.
///
/// @uptrace{SWS_PER_00406, 4137e35e295cdb758fc7c0fdb6cb0491136605f0}
/// @uptrace{SWS_PER_00492, f894cccdbf933188fa902574e80ce609b49e8b71}
/// @threadsafety{re-entrant}
/// @param[in] The shortName path of a PortPrototype typed by a PersistencyFileProxyInterface.
/// @returns A Result, containing the occupied space in bytes, or one of the errors defined for Persistency in PerErrc.
ara::core::Result<std::uint64_t> GetCurrentFileStorageSize(const ara::core::InstanceSpecifier& port) noexcept;

/// @brief Resets the whole File Storage with initial content from manifest file.
///
/// @uptrace{SWS_PER_00336, e36317206271c526918ecd1563c689ace95e9d60}
/// @uptrace{SWS_PER_00478, 80c353f31d0019b7db6391d6f5d3d1a67dd5bc61}
/// @threadsafety{re-entrant}
/// @param[in] The shortName path of a PortPrototype typed by a PersistencyFileProxyInterface.
/// @returns The success of the operation.
ara::core::Result<void> ResetAllFiles(const ara::core::InstanceSpecifier& port) noexcept;

/// @brief Recovers a File Storage, including all files.
///
/// @uptrace{SWS_PER_00335, 94577af03e882f270c318d9352891eba9934433c}
/// @uptrace{SWS_PER_00454, 0ea446a0c74eea34d28c044336b98e7dc0d9aebe}
/// @threadsafety{re-entrant}
/// @param[in] fs The shortName path of a PortPrototype typed by a PersistencyFileStorageInterface.
/// @returns A Result of void
ara::core::Result<void> RecoverAllFiles(const ara::core::InstanceSpecifier& fs) noexcept;

}  // namespace per
}  // namespace ara

#endif  // ARA_PER_FILE_STORAGE_H_
