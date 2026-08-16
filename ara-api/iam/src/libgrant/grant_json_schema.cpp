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

#include "ara/iam/ifc/grant/grant_json_schema.h"
#include "ara/iam/ifc/grant/grant_constants.h"
namespace ara
{
namespace iam
{
namespace ifc
{
namespace grant
{

namespace
{
/// @brief Json schema for validation purposes
const ara::core::String schema(R""""(
    {
    "$id": "https://example.com/arrays.schema.json",
    "$schema": "http://json-schema.org/draft-07/schema#",
    "description": "A representation of grants for identity and access management (IAM)",
    "type": "object",
        "properties": {
            "grants": {
                "type": "array",
                "items": {
                    "anyOf": [ {
                        "$ref": "#/definitions/GrantDemoFC"
                    } ]
                }
            }
        },
        "definitions": {
            "GrantDemoFC": {
                "type": "object",
                "required": [ "type", "DemoFile"],
                "properties": {
                    "type": {
                        "type": "string",
                        "const": "GrantDemoFC",
                        "description": "Type of the grant."
                    },
                    "DemoFile": {
                        "type": "string",
                        "description": "Additional attribute for this grant"
                    }
                }
            }
        }
    }
    )"""");

static_assert(static_cast<std::underlying_type<ara::iam::ifc::grant::EGrantType>::type>(
                  ara::iam::ifc::grant::EGrantType::kGrantCount)
        == 1,
    "Schema may need to be updated");

}  // namespace

const ara::core::String& GetJsonSchema()
{
    return schema;
}

}  // namespace grant
}  // namespace ifc
}  // namespace iam
}  // namespace ara
