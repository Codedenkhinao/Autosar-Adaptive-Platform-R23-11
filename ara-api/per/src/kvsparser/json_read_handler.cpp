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

#include "json_read_handler.h"

#include "ara/per/per_error_domain.h"
#include "ara/core/string.h"
#include "ara/core/abort.h"

#include "ara/per/kvsparser/json_parser.h"
#include "ara/per/kvstype/internal_access.h"
#include "ara/per/kvstype/kvs_type_impl_internal_type.h"
#include "ara/per/utility/smartptr.h"

using ara::core::ErrorCode;
using ara::per::kvstype::InternalAccess;
using ara::per::kvstype::KvsType;
using ara::per::PerErrc;
using ara::per::smartptr::make_unique;

#define CHECK_PARSE_STATE() \
    {                       \
        if (!newItem_)      \
            return false;   \
    }

namespace ara
{
namespace per
{
namespace kvsparser
{

ara::core::Result<kvs_items_t> JsonReadHandler::GetResult()
{
    return error_ ? ara::core::Result<kvs_items_t>::FromError(std::move(*error_))
                  : ara::core::Result<kvs_items_t>::FromValue(std::move(storingOrder_));
}

bool JsonReadHandler::Bool(bool b)
{
    CHECK_PARSE_STATE();

    InternalAccess::GetInternalValue(*newItem_).Add(b);
    return true;
}

bool JsonReadHandler::Int(std::int32_t i)
{
    CHECK_PARSE_STATE();

    InternalAccess::GetInternalValue(*newItem_).Add(static_cast<std::int64_t>(i));
    return true;
}

bool JsonReadHandler::Int64(std::int64_t i)
{
    CHECK_PARSE_STATE();

    InternalAccess::GetInternalValue(*newItem_).Add(i);
    return true;
}

void JsonReadHandler::UseCRC(bool use)
{
    useCRC_ = use;
}

bool JsonReadHandler::Uint(std::uint32_t u)
{
    CHECK_PARSE_STATE();

    if (keyState_ == KeyState::kChecksum) {
        InternalAccess::SetChecksum(*newItem_, u);
    } else {
        // If a positive signed integer was stored, it must be specially handled,
        // as this callback is called for all positive integers.
        switch (InternalAccess::GetType(*newItem_)) {
        case KvsType::Type::kSInt8:
        case KvsType::Type::kSInt16:
        case KvsType::Type::kSInt32:
        case KvsType::Type::kSInt64:  // This is needed if a small value of type int64 is found
            InternalAccess::GetInternalValue(*newItem_).Add(static_cast<std::int64_t>(u));
            break;
        default:
            InternalAccess::GetInternalValue(*newItem_).Add(static_cast<std::uint64_t>(u));
            break;
        }
    }

    return true;
}

bool JsonReadHandler::Uint64(std::uint64_t u)
{
    CHECK_PARSE_STATE();

    // If a positive signed integer was stored, it must be specially handled,
    // as this callback is called for all positive integers.
    if (InternalAccess::GetType(*newItem_) == KvsType::Type::kSInt64) {
        InternalAccess::GetInternalValue(*newItem_).Add(static_cast<std::int64_t>(u));
    } else {
        InternalAccess::GetInternalValue(*newItem_).Add(u);
    }
    return true;
}

bool JsonReadHandler::Double(double d)
{
    CHECK_PARSE_STATE();

    InternalAccess::GetInternalValue(*newItem_).Add(d);
    return true;
}

bool JsonReadHandler::String(const char* str, rapidjson::SizeType, bool)
{
    CHECK_PARSE_STATE();

    // "key" found, expect the actual name to be found
    ara::core::String value(str);
    if ((currentState_ == State::kMainObject) && (keyState_ == KeyState::kKey)) {
        InternalAccess::SetKey(*newItem_, value);
        keyState_ = KeyState::kNotActive;
    } else if ((currentState_ == State::kMainObject) && (keyState_ == KeyState::kDocumentation)) {
        // "documentation" found, expect a following string
        InternalAccess::SetDocumentation(*newItem_, value);
        keyState_ = KeyState::kNotActive;
    } else {
        // Otherwise we get here while parsing the value-objects
        // Either "string" or "binary" are expected
        // Check what is the current type, assign the string to the right location
        if (InternalAccess::GetInternalType(*newItem_) == KvsType::Type::kString) {
            InternalAccess::GetInternalValue(*newItem_).Add(value);
        } else if ((InternalAccess::GetInternalType(*newItem_) == KvsType::Type::kBinary)) {
            InternalAccess::GetInternalValue(*newItem_).Add(value);
        }
    }
    return true;
}

bool JsonReadHandler::Null()
{
    return true;
}

bool JsonReadHandler::Key(const char* str, rapidjson::SizeType, bool)
{
    if (currentState_ == State::kMainObject) {
        if (ara::core::String("key").compare(str) == 0) {
            keyState_ = KeyState::kKey;
        }
        if (ara::core::String("checksum").compare(str) == 0) {
            keyState_ = KeyState::kChecksum;
        }
        if (ara::core::String("version").compare(str) == 0) {
            keyState_ = KeyState::kVersion;
        }
        if (ara::core::String("documentation").compare(str) == 0) {
            keyState_ = KeyState::kDocumentation;
        }
    } else if (currentState_ == State::kValueObject) {
        // Check if the key-contains a "[]", and remove it
        // Value state continues until end object it received.
        // thus array parsing does not need any extra effortb
        ara::core::String tempstr(str);

        if (tempstr.find("[]") != ara::core::String::npos) {
            tempstr.erase(tempstr.find("[]"), 2);
            InternalAccess::GetInternalValue(*newItem_).SetParsedAsArray(true);
        }

        auto kvsTypeAsString = InternalAccess::getKvsTypeFromString(*newItem_, tempstr);
        InternalAccess::SetInternalType(*newItem_, kvsTypeAsString);
    }
    return true;
}

bool JsonReadHandler::StartObject()
{
    // No current object being constructed, create a new one
    if (currentState_ == State::kInit) {
        try {
            newItem_ = make_unique<KvsType>();
        } catch (...) {  // Capture all exceptions
            ara::core::Abort("Failed to return unique handle");
        }

        currentState_ = State::kMainObject;
    } else if (currentState_ == State::kMainObject) {
        // New object is also found when a value-object is found
        currentState_ = State::kValueObject;
    } else if (currentState_ == State::kValueObject) {
        objectStack_.push(std::move(newItem_));
        try {
            newItem_ = make_unique<KvsType>();
        } catch (...) {  // Capture all exceptions
            ara::core::Abort("Failed to return unique handle");
        }
        objectParseStateStack_.push(currentState_);
        currentState_ = State::kMainObject;
    }
    return true;
}

/// @uptrace{SWS_PER_00539, 467ae6f67d07f955f46323e81168d29ca9885e00}
bool JsonReadHandler::EndObject(rapidjson::SizeType)
{
    if (currentState_ == State::kValueObject) {
        currentState_ = State::kMainObject;
    } else if (currentState_ == State::kMainObject) {
        if (!newItem_) {
            return false;
        }

        // Object is ready, check and update checksum status
        if (!CompareCrcAndUpdateStatus(*newItem_)) {
            return false;
        }

        // set the flag 'isCorrupted_' to true if the parsed object is corrupted
        isCorrupted_ |= (InternalAccess::GetStatus(*newItem_) == KvsType::Status::kIntegrityCorrupted);

        // Prepare for the next object

        // Parsing the "object tree" ready.
        // Store to the main data-structure
        if (objectStack_.size() == 0) {
            // kvstype object may contains multiple different types of objects in it.
            // On the whole,set the status of the kvstype object to checksum error if any one of the objects inside
            // the kvstype object is corrupted.
            if (isCorrupted_) {
                InternalAccess::SetStatus(*newItem_, KvsType::Status::kIntegrityCorrupted);
                isCorrupted_ = false;
            }

            storingOrder_.emplace_back(std::move(*newItem_));
            currentState_ = State::kInit;
        } else {
            // Temporary pointer to the "new object being created"
            auto tmp = std::move(newItem_);

            // Replace the "new object being created" with the
            // previously stored one
            newItem_ = std::move(objectStack_.top());

            // Store the newly parsed object as a sub-object
            // of the parent.
            auto added = InternalAccess::GetInternalValue(*newItem_).Add(*tmp);
            if (!added) {
                error_ = make_unique<ErrorCode>(added.Error());
                return false;
            }

            objectStack_.pop();

            // Pop and replace the state machine status
            currentState_ = objectParseStateStack_.top();
            objectParseStateStack_.pop();
        }
    } else {
        ara::core::Abort("Invalid state");
    }

    return true;
}

bool JsonReadHandler::StartArray()
{
    return true;
}

bool JsonReadHandler::EndArray(rapidjson::SizeType)
{
    return true;
}

bool JsonReadHandler::RawNumber(const char*, rapidjson::SizeType, bool)
{
    return false;
}

/// @uptrace{SWS_PER_00539, 467ae6f67d07f955f46323e81168d29ca9885e00}
bool JsonReadHandler::CompareCrcAndUpdateStatus(KvsType& item)
{
    if (useCRC_) {
        auto calculatedChecksum = CalculateChecksum(item);
        if (!calculatedChecksum) {
            error_ = make_unique<ErrorCode>(calculatedChecksum.Error());
            return false;
        }

        if (calculatedChecksum.Value() == InternalAccess::GetChecksum(item)) {
            InternalAccess::SetStatus(item, KvsType::Status::kSuccess);
        } else {
            InternalAccess::SetStatus(item, KvsType::Status::kIntegrityCorrupted);
        }
    } else {
        InternalAccess::SetStatus(item, KvsType::Status::kSuccess);
    }

    return true;
}

}  // namespace kvsparser
}  // namespace per
}  // namespace ara
