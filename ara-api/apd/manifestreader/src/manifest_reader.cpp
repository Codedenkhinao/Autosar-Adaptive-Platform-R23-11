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

#include "apd/manifestreader/parse_manifest.h"

#include "apd/manifestreader/manifest_reader.h"
#include "apd/manifestreader/manifest.h"
#include "apd/manifestreader/manifestreader_error_domain.h"

#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "rapidjson/error/en.h"

#include <iostream>
#include <fstream>
#include <streambuf>

namespace apd
{
namespace manifestreader
{

ara::core::Result<std::unique_ptr<Manifest>> ParseManifest(ara::core::StringView jsonString,
    ara::core::StringView path) noexcept
{
    rapidjson::Document document;
    document.Parse(jsonString.data());

    if (path.empty()) {
        path = "inline data";
    }

    if (document.HasParseError()) {
        std::cerr << "libmanifestreader:Error in " << path << " at offset "
                  << static_cast<unsigned>(document.GetErrorOffset()) << ": "
                  << GetParseError_En(document.GetParseError()) << "\n";
        return ara::core::Result<std::unique_ptr<Manifest>>::FromError(ManifestReaderErrc::kParsing);
    }

    return std::make_unique<Manifest>(std::move(document));
}

ara::core::Result<std::unique_ptr<Manifest>> OpenManifest(ara::core::StringView path) noexcept
{
    std::ifstream fileStream(path.data());

    if (!fileStream.is_open()) {
        return ara::core::Result<std::unique_ptr<Manifest>>::FromError(ManifestReaderErrc::kOpenFile);
    }

    ara::core::String str((std::istreambuf_iterator<char>(fileStream)), std::istreambuf_iterator<char>());

    return ParseManifest(str, path);
}

}  // namespace manifestreader
}  // namespace apd
