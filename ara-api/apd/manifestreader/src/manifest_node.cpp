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

#include "apd/manifestreader/manifest_node.h"
#include "apd/manifestreader/manifestreader_error_domain.h"

#include "rapidjson/pointer.h"

#include <iostream>
#include <algorithm>

namespace apd
{
namespace manifestreader
{

ara::core::Result<void> ManifestNode::Iterate(ara::core::StringView key,
    std::function<void(ManifestNode const&)> callback) const noexcept
{
    auto valueRes = GetValueByPath(key);
    if (!valueRes) {
        return ara::core::Result<void>::FromError(valueRes.Error());
    }
    const rapidjson::Value& v = *valueRes.Value();

    if (!v.IsArray()) {
        return ara::core::Result<void>::FromError(ManifestReaderErrc::kInvalidTypeRequested);
    }

    for (rapidjson::SizeType i = 0; i < v.Size(); i++) {
        callback(ManifestNode(v[i]));
    }

    return {};
}

ara::core::Result<const rapidjson::Value*> ManifestNode::GetValueByPath(ara::core::StringView key) const noexcept
{
    ara::core::String path(key.begin(), key.end());

    if (!path.empty()) {
        std::replace(path.begin(), path.end(), '.', '/');
        std::replace(path.begin(), path.end(), '[', '/');
        path.erase(std::remove(path.begin(), path.end(), ']'), path.end());

        if (path.begin()[0] != '/') {
            path = ara::core::String("/") + path;
        }
    }

    rapidjson::Pointer pointer(path.c_str());
    if (!pointer.IsValid()) {
        return ara::core::Result<const rapidjson::Value*>::FromError(ManifestReaderErrc::kParsing);
    }

    const rapidjson::Value* v = pointer.Get(node_);
    if (!v) {
        return ara::core::Result<const rapidjson::Value*>::FromError(ManifestReaderErrc::kKeyNotFound);
    }

    return v;
}

}  // namespace manifestreader
}  // namespace apd
