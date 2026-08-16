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

/**********************************************************************************************************************
 *  INCLUDES
 *********************************************************************************************************************/
#include "apd/rest/header.h"

namespace apd
{
namespace rest
{

RequestHeader::RequestHeader(RequestMethod request_method, Uri uri)
    : Header(uri)
    , request_method_(request_method)
{ }

RequestMethod RequestHeader::GetMethod() const noexcept
{
    return request_method_;
}

void RequestHeader::SetMethod(RequestMethod met)
{
    request_method_ = met;
}

const Uri& Header::GetUri() const noexcept
{
    return uri_;
}

void Header::SetUri(const Uri& uri)
{
    uri_ = Uri(uri);
}

void Header::SetUri(Uri&& uri)
{
    uri_ = std::move(uri);
}

ReplyHeader::ReplyHeader(int status, Uri uri)
    : Header(status, uri)
{ }

Header::Header(Uri uri)
    : uri_(uri)
{ }

Header::Header(int status, Uri uri)
    : status_(status)
    , uri_(uri)
{ }

int Header::GetStatus() const noexcept
{
    return status_;
}

void Header::SetStatus(int code) noexcept
{
    status_ = code;
}

bool Header::HasField(const StringView& key) const
{
    return (fields_.count(key) > 0);
}

bool Header::InsertField(const StringView& key, const StringView& value)
{
    return fields_.insert(make_pair(key, value)).second;
}

bool Header::EraseField(const StringView& key) noexcept
{
    bool retVal = false;
    ara::core::Map<StringView, StringView>::iterator fieldIterator = fields_.find(key);
    if (fieldIterator != fields_.end()) {
        fields_.erase(fieldIterator);
        retVal = true;
    }

    return retVal;
}

StringView Header::GetField(const StringView& key) const
{
    return fields_.at(key);
}

void Header::SetField(const StringView& key, const StringView& value) noexcept
{
    fields_[key] = value;
}

std::size_t Header::NumFields() const noexcept
{
    return fields_.size();
}

void Header::ClearFields() noexcept
{
    fields_.clear();
}

FieldIteratorRange Header::GetFields() noexcept
{
    return MakeIteratorRange(fields_.begin(), fields_.end());
}

ConstFieldIteratorRange Header::GetFields() const noexcept
{
    return MakeIteratorRange(fields_.begin(), fields_.end());
}

}  // namespace rest
}  // namespace apd
