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

#include "extraction/lib_poco_zip_extractor.h"

#include "Poco/Delegate.h"
#include "Poco/Zip/Decompress.h"
#include "Poco/Zip/ZipLocalFileHeader.h"
#include "ara/log/logger.h"
#include "ara/core/string.h"

#include <iostream>

namespace ara
{
namespace ucm
{
namespace libs
{

static ara::log::Logger& logger()
{
    static ara::log::Logger& loggerInstance
        = ara::log::CreateLogger("LPZE", "LibPocoZipExtractor context", ara::log::LogLevel::kVerbose);
    return loggerInstance;
}

LibPocoZipExtractor::LibPocoZipExtractor(const Filesystem& fs)
    : SoftwarePackageExtractor()
    , fs_(fs)
{ }

void LibPocoZipExtractor::OnDecompressOk(const void*, LibPocoZipExtractor::DecompressOkInfo& info)
{
    isProcessed_ = true;
    const auto fileName{info.first.getFileName()};
    logger().LogDebug() << __func__ << "extracted" << fileName;
    if (!info.first.isFile()) {
        return;
    }

    if (info.second.depth() < 1 || info.second[info.second.depth() - 1] != "bin") {
        return;
    }

    const auto filePath{lastExtractionDirectory_ + "/" + info.second.toString()};
    if (!fs_.ChangeFilePermissions(filePath, boost::filesystem::add_perms | boost::filesystem::owner_exe)) {
        logger().LogError() << __func__ << "failed to mark" << fileName << "as \"executable\"";
    }
}

void LibPocoZipExtractor::OnDecompressError(const void*, LibPocoZipExtractor::DecompressErrorInfo& info)
{
    isSuccessful_ = false;
    logger().LogError() << "Failed to extract:" << info.first.getFileName().c_str() << "because of"
                        << info.second.c_str();
}

bool LibPocoZipExtractor::Extract(const ara::core::String& archivePath,
    const ara::core::String& extractionDirectory,
    const ara::core::String& id)
{
    lastExtractionDirectory_ = extractionDirectory;
    isSuccessful_ = true;
    isProcessed_ = false;
    // it is necesseray to keep track of all extraction directories
    // because several transferExit() call may happen before the next ProcessSwPackage() call
    extractionDirectories_.emplace_back(extractionDirectory);

    // create input file based stream
    std::ifstream archiveStream(archivePath.c_str(), std::ios::binary);
    if (!archiveStream.is_open() || !archiveStream.good()) {
        logger().LogError() << __func__ << "failed to open archive" << archivePath;
        return false;
    }

    try {
        // create a Decompress object
        Poco::Zip::Decompress dec{archiveStream, {extractionDirectory.c_str()}};
        // assign handlers
        dec.EOk += Poco::Delegate<LibPocoZipExtractor, DecompressOkInfo>(this, &LibPocoZipExtractor::OnDecompressOk);
        dec.EError
            += Poco::Delegate<LibPocoZipExtractor, DecompressErrorInfo>(this, &LibPocoZipExtractor::OnDecompressError);
        // actually decompress an archive
        dec.decompressAllFiles();
    } catch (const Poco::Exception& e) {
        logger().LogError() << __func__ << "failed to extract an archive" << e.displayText();
    }

    if (isSuccessful_ && isProcessed_) {
        logger().LogDebug() << __func__ << "successfully extracted" << archivePath << "to" << extractionDirectory;
        return true;
    }

    fs_.RemoveFile(archivePath);
    Cleanup(id);
    return false;
}

void LibPocoZipExtractor::Cleanup(const ara::core::String& id)
{
    // need to find the correct directory to Cleanup (i.e. the one corresponding to the passed transfer ID)
    for (auto const& extractionDirectory : extractionDirectories_) {
        ara::core::String transferIdToCleanUp;
        std::size_t last_path_separator_position(extractionDirectory.find_last_of("/"));
        if (last_path_separator_position != ara::core::String::npos) {
            transferIdToCleanUp = extractionDirectory.substr(last_path_separator_position + 1, ara::core::String::npos);
        }

        if (transferIdToCleanUp == id) {
            if (!extractionDirectory.empty() && fs_.DoesDirectoryExist(extractionDirectory)) {
                fs_.RemoveDirectory(extractionDirectory);
                logger().LogInfo() << __func__ << "removed directory" << extractionDirectory;
            }
        }
    }
}

}  // namespace libs
}  // namespace ucm
}  // namespace ara
