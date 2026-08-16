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
#include "apd/rest/uri.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>

#include "apd/rest/cpp14_backport.h"
#include "apd/rest/string.h"

namespace apd
{
namespace rest
{

/**
 * \brief Empty string.
 */
static char EMPTY[] = "";

Uri::Uri(Allocator* allocator)
    : scheme_()
    , user_info_()
    , host_()
    , port_()
    , path_()
    , query_()
    , fragment_()
    , is_relative_(false)
{
    (void)allocator;
}

Uri::Uri(const StringView& uri, Allocator* allocator)
    : scheme_()
    , user_info_()
    , host_()
    , port_()
    , path_()
    , query_()
    , fragment_()
    , is_relative_(false)
{
    (void)allocator;
    ParseUri(uri);
}

Uri::Uri(const Uri& other) noexcept
    : scheme_()
    , user_info_()
    , host_()
    , port_()
    , path_()
    , query_()
    , fragment_()
    , is_relative_(other.IsRelative())
{
    if (other.scheme_) {
        scheme_ = apd::rest::language::make_unique<StringView>(other.scheme_->begin(), other.scheme_->end());
    }
    if (other.user_info_) {
        user_info_ = apd::rest::language::make_unique<StringView>(other.user_info_->begin(), other.user_info_->end());
    }
    if (other.host_) {
        host_ = apd::rest::language::make_unique<StringView>(other.host_->begin(), other.host_->end());
    }
    if (other.port_) {
        port_ = apd::rest::language::make_unique<StringView>(other.port_->begin(), other.port_->end());
    }
    if (other.path_) {
        path_ = apd::rest::language::make_unique<Path>(other.GetPath());
    }
    if (other.query_) {
        query_ = apd::rest::language::make_unique<Query>(other.GetQuery());
    }
    if (other.fragment_) {
        fragment_ = apd::rest::language::make_unique<StringView>(other.fragment_->begin(), other.fragment_->end());
    }
}

Uri::Uri(Uri&& other) noexcept
    : scheme_()
    , user_info_()
    , host_()
    , port_()
    , path_()
    , query_()
    , fragment_()
    , is_relative_()
{
    scheme_ = std::move(other.scheme_);
    user_info_ = std::move(other.user_info_);
    host_ = std::move(other.host_);
    port_ = std::move(other.port_);
    path_ = std::move(other.path_);
    query_ = std::move(other.query_);
    fragment_ = std::move(other.fragment_);
    is_relative_ = std::move(other.IsRelative());
}

Uri& Uri::operator=(Uri&& other) noexcept
{
    assert(this != &other);
    scheme_ = std::move(other.scheme_);
    user_info_ = std::move(other.user_info_);
    host_ = std::move(other.host_);
    port_ = std::move(other.port_);
    path_ = std::move(other.path_);
    query_ = std::move(other.query_);
    fragment_ = std::move(other.fragment_);
    is_relative_ = std::move(other.IsRelative());
    return *this;
}

Uri& Uri::operator=(Uri& other) noexcept
{
    assert(this != &other);

    if (other.scheme_) {
        scheme_ = apd::rest::language::make_unique<StringView>(other.scheme_->begin(), other.scheme_->end());
    }
    if (other.user_info_) {
        user_info_ = apd::rest::language::make_unique<StringView>(other.user_info_->begin(), other.user_info_->end());
    }
    if (other.host_) {
        host_ = apd::rest::language::make_unique<StringView>(other.host_->begin(), other.host_->end());
    }
    if (other.port_) {
        port_ = apd::rest::language::make_unique<StringView>(other.port_->begin(), other.port_->end());
    }
    if (other.path_) {
        path_ = apd::rest::language::make_unique<Path>(other.GetPath());
    }
    if (other.query_) {
        query_ = apd::rest::language::make_unique<Query>(other.GetQuery());
    }
    if (other.fragment_) {
        fragment_ = apd::rest::language::make_unique<StringView>(other.fragment_->begin(), other.fragment_->end());
    }
    return *this;
}

void Uri::ParseUri(const StringView& uri)
{
    //  scheme:[//[user[:password]@]host[:port]][/path][?query][#fragment]
    if (uri.length() == 0) {
        return;
    }
    StringView::const_iterator uri_end = uri.end();
    StringView::const_iterator query_start = std::find(uri.begin(), uri_end, '?');
    StringView::const_iterator fragment_start = std::find(uri.begin(), uri_end, '#');
    StringView::const_iterator userinfo_start = std::find(uri.begin(), uri_end, '@');
    StringView::const_iterator scheme_begin = uri.begin();

    // scheme
    StringView::const_iterator scheme_end = std::find(scheme_begin, uri_end, ':');
    if (scheme_end != uri_end) {
        StringView prot = &*(scheme_end);
        if ((prot.length() > 3) && (prot.substr(0, 3) == "://")) {
            scheme_ = apd::rest::language::make_unique<StringView>(scheme_begin, scheme_end);
            scheme_end += 3;  //      ://
        } else {
            scheme_end = uri.begin();  // no scheme
        }
    } else {
        scheme_end = uri.begin();  // no scheme
    }

    // userinfo
    if (userinfo_start != uri_end) {
        StringView userinfo(scheme_end, userinfo_start);
        user_info_ = apd::rest::language::make_unique<StringView>(userinfo);
    }

    // host
    StringView::const_iterator hostStart = scheme_end;
    StringView::const_iterator pathStart = std::find(hostStart, uri_end, '/');  // get pathStart

    StringView::const_iterator hostEnd
        = std::find(scheme_end, (pathStart != uri_end) ? pathStart : query_start, ':');  // check for port

    host_ = apd::rest::language::make_unique<StringView>(hostStart, hostEnd);

    // port
    if ((hostEnd != uri_end) && ((&*(hostEnd))[0] == ':')) {
        // found port
        ++hostEnd;
        StringView::const_iterator portEnd = (pathStart != uri_end) ? pathStart : query_start;
        port_ = apd::rest::language::make_unique<StringView>(hostEnd, portEnd);
    }

    // path
    if (pathStart != uri_end) {
        StringView path(pathStart, query_start);
        path_ = apd::rest::language::make_unique<Path>(path);
    }

    // query
    if (query_start != uri_end) {
        StringView query;
        if (*query_start == '?') {
            // skip the leading ?
            query = StringView(++query_start, fragment_start);
        } else {
            query = StringView(query_start, fragment_start);
        }
        query_ = apd::rest::language::make_unique<Query>(query);
    }
    // fragment
    if (fragment_start != uri_end) {
        StringView fragment(fragment_start, uri_end);
        fragment.erase(0, 1);  // remove '#'
        fragment = Decode(fragment);
        fragment_ = apd::rest::language::make_unique<StringView>(fragment);
    }
}

bool Uri::HasScheme() const noexcept
{
    bool ret_val = (scheme_ != 0) ? (!scheme_->empty()) : false;
    return ret_val;
}

StringView Uri::GetScheme() const noexcept(std::is_nothrow_constructible<StringView>::value)
{
    if (scheme_) {
        return *scheme_;
    } else {
        return EMPTY;
    }
}

bool Uri::HasUserInfo() const noexcept
{
    bool ret_val = (user_info_ != 0) ? (!user_info_->empty()) : false;
    return ret_val;
}

StringView Uri::GetUserinfo() const noexcept(std::is_nothrow_constructible<StringView>::value)
{
    if (user_info_) {
        return *user_info_;
    } else {
        return EMPTY;
    }
}

bool Uri::HasHost() const noexcept
{
    bool ret_val = (host_ != 0) ? (!host_->empty()) : false;
    return ret_val;
}

StringView Uri::GetHost() const noexcept(std::is_nothrow_constructible<StringView>::value)
{
    if (host_) {
        return *host_;
    } else {
        return EMPTY;
    }
}

bool Uri::HasPort() const noexcept
{
    bool ret_val = (port_ != 0) ? (!port_->empty()) : false;
    return ret_val;
}

int Uri::GetPort() const
{
    if (port_) {
        char* end;
        errno = 0;
        std::int64_t port = std::strtol(port_->c_str(), &end, 10);  // does not throw
        if (*end == *(port_->end())) {
            // conversion complete
            return static_cast<int>(port);
        } else {
            // conversion incomplete
            throw IllegalUriFormatException("Stored port information is invalid.");
        }
    }
    return PORT_NOT_FOUND;
}

bool Uri::HasPath() const noexcept
{
    bool ret_val = (path_ != 0) ? (path_->NumSegments()) : false;
    return ret_val;
}

const Uri::Path& Uri::GetPath() const noexcept
{
    return *path_;
}

bool Uri::HasQuery() const noexcept
{
    bool ret_val = (query_ != 0) ? (query_->NumParameters()) : false;
    return ret_val;
}

const Uri::Query& Uri::GetQuery() const noexcept
{
    return *query_;
}

bool Uri::HasFragment() const noexcept
{
    bool ret_val = (fragment_ != 0) ? (!fragment_->empty()) : false;
    return ret_val;
}

StringView Uri::GetFragment() const
{
    if (fragment_) {
        return *fragment_;
    } else {
        return EMPTY;
    }
}

bool Uri::IsEmpty() const noexcept
{
    return !(HasFragment() || HasHost() || HasPath() || HasPort() || HasScheme() || HasUserInfo() || HasQuery());
}

bool Uri::IsRelative() const noexcept
{
    return !HasScheme();
}

/************************************************/
/****************URI::PATH***********************/
/************************************************/

Uri::Path::Path(StringView& path)
    : segments_()
{
    // Divide into Segments
    // erase the leading '/'
    if (path.at(0) == '/') {
        path.erase(0, 1);
    }
    std::stringstream buf(path);
    StringView token;
    while (std::getline(buf, token, '/')) {
        token = Decode(token);
        segments_.push_back(Segment(token));
    }
}

std::size_t Uri::Path::NumSegments() const noexcept
{
    return segments_.size();
}

String Uri::Path::GetAsString() const
{
    String ret;
    size_t string_size{0};
    // allocate enough space
    for (auto& seg : segments_) {
        string_size += seg.Get().size();
    }
    ret.reserve(string_size + segments_.size());  // number of characters + number of segments for each '/'

    for (auto& seg : segments_) {
        ret += '/';
        ret += seg.Get();
    }
    return ret;
}

/************************************************/
/****************URI::PATH::SEGMENT**************/
/************************************************/

StringView Uri::Path::Segment::Get() const
{
    if (!segment_.empty()) {
        return segment_;
    } else {
        return EMPTY;
    }
}

/************************************************/
/****************URI::QUERY**********************/
/************************************************/

Uri::Query::Query(const StringView& query)
    : parameters_()
{
    std::stringstream buf(query);
    StringView token;
    while (std::getline(buf, token, '&')) {
        parameters_.emplace_back(token);
    }
}

std::size_t Uri::Query::NumParameters() const noexcept
{
    return parameters_.size();
}

const Uri::Query::Parameter& Uri::Query::GetParameter(std::size_t parameter_number) const noexcept
{
    return parameters_.at(parameter_number);
}

bool Uri::Query::HasKey(StringView requested_key) noexcept
{
    for (auto const& param : parameters_) {
        if (param.GetKey() == requested_key) {
            return true;
        }
    }
    return false;
}

/************************************************/
/****************URI::QUERY::PARAMETER***********/
/************************************************/

Uri::Query::Parameter::Parameter(const StringView& param)
    : key_()
    , value_()
{
    // Split parameters
    if (param.size() > 0) {
        auto value_begin = std::find(param.begin(), param.end(), '=');

        if (param.at(0) == '?') {
            // remove the leading '?' from key
            key_ = StringView(++param.begin(), value_begin);
            key_ = Decode(key_);
        } else {
            key_ = StringView(param.begin(), value_begin);
            key_ = Decode(key_);
        }

        value_ = StringView(++value_begin, param.end());
        value_ = Decode(value_);
    }
}

StringView Uri::Query::Parameter::GetKey() const
{
    return key_;
}

template <typename T>
T apd::rest::Uri::Query::Parameter::GetKeyAs() const
{
    return static_cast<T>(key_);
}

StringView Uri::Query::Parameter::GetValue() const
{
    return value_;
}

template <typename T>
T apd::rest::Uri::Query::Parameter::GetValueAs() const
{
    return static_cast<T>(value_);
}

/************************************************/
/****************URI::Builder********************/
/************************************************/

Uri::Builder::Builder(Allocator* allocator)
    : uri_("")
{
    (void)allocator;
}

Uri::Builder::Builder(const Uri& uri, Allocator* allocator)
    : uri_(uri)
{
    (void)allocator;
}

Uri::Builder::Builder(Uri&& uri, Allocator* allocator)
    : uri_(uri)
{
    (void)allocator;
}

/************************************************/
/****************URI Utilities*******************/
/************************************************/

/**
 * \brief Encode string
 */
String Encode(const String& to_encode)
{
    String out;
    out.reserve(256);  // reserve a buffer up front to avoid re-allocations.
    std::ostringstream encoded(out);
    encoded.fill('0');  // fill character used to pad the output conversion.
    encoded << std::hex;  // set numeric base of encoded to hex.

    for (auto i = to_encode.begin(); i != to_encode.end(); i++) {
        // Keep alphanumeric and other non reserved characters intact
        if (std::isalnum(*i) || *i == '-' || *i == '_' || *i == '.' || *i == '~') {
            encoded << *i;
            continue;
        }
        // percent-encoded characters
        encoded << std::uppercase;
        encoded << '%' << std::setw(2) << static_cast<unsigned int>(*i);
        encoded << std::nouppercase;
    }
    return encoded.str();
}

/**
 * \brief Decode String
 */
String Decode(const String& to_decode)
{
    std::ostringstream decoded;
    decoded.fill('0');  // fill character used to pad the output conversion.
    decoded << std::hex;  // set numeric base of decoded to hex.

    for (auto i = to_decode.begin(); i != to_decode.end(); i++) {
        // Keep alphanumeric and other non reserved characters intact
        if (std::isalnum(*i) || *i == '-' || *i == '_' || *i == '.' || *i == '~') {
            decoded << *i;
            continue;
        }
        // percent-decoded characters
        i++;  // skip the '%' character

        if (i == to_decode.end()) {
            throw std::runtime_error("Reached end of string while skipping percent sign.");
        }
        String tmp{*i};
        i++;
        if (i == to_decode.end()) {
            throw std::runtime_error("Reached end of string while advancing to second digit.");
        }
        tmp += *i;  // string representation of the value e.g. "20" for %20
        char* end;
        std::int64_t result = std::strtol(tmp.c_str(), &end, 16);
        if (*end == *tmp.end()) {
            // conversion complete
            decoded << static_cast<char>(result);
        }
    }
    return decoded.str();
}

namespace
{

/**
 * \brief Append query as string
 */
void AppendQueryAsString(const Uri& in, String* out, bool encode = false)
{
    assert(out);
    if (in.HasQuery()) {
        *out += "?";
        for (unsigned char i = 0; i < in.GetQuery().NumParameters(); i++) {
            if (i != 0) {
                *out += "&";
            }
            if (encode) {
                *out += Encode(in.GetQuery().GetParameter(i).GetKey());
                *out += "=";
                *out += Encode(in.GetQuery().GetParameter(i).GetValue());
            } else {
                *out += in.GetQuery().GetParameter(i).GetKey();
                *out += "=";
                *out += in.GetQuery().GetParameter(i).GetValue();
            }
        }
    }
}

/**
 * \brief Append path to string.
 */
void AppendPathAsString(const Uri& in, String* out, bool encode = false)
{
    assert(out);
    if (in.HasPath()) {
        Uri::Path path = in.GetPath();
        for (auto segment : path.GetSegmentsVector()) {
            *out += "/";
            if (encode) {
                *out += Encode(segment.Get());
            } else {
                *out += segment.Get();
            }
        }
    }
}

/**
 * \brief Append scheme to string.
 */
void AppendSchemeAsString(const Uri& in, String* out, bool encode = false)
{
    assert(out);
    if (in.HasScheme()) {
        if (encode) {
            *out += Encode(in.GetScheme());
        } else {
            *out += in.GetScheme();
        }
        *out += "://";
    }
}

/**
 * \brief Append user info to string.
 */
void AppendUserInfoAsString(const Uri& in, String* out, bool encode = false)
{
    assert(out);
    if (in.HasUserInfo()) {
        if (encode) {
            *out += Encode(in.GetUserinfo());
        } else {
            *out += in.GetUserinfo();
        }
        *out += "@";
    }
}

/**
 * \brief Append host to string.
 */
void AppendHostAsString(const Uri& in, String* out, bool encode = false)
{
    assert(out);
    if (in.HasHost()) {
        if (encode) {
            *out += Encode(in.GetHost());
        } else {
            *out += in.GetHost();
        }
    }
}

/**
 * \brief Append port to string.
 */
void AppendPortAsString(const Uri& in, String* out)
{
    assert(out);
    if (in.HasPort()) {
        *out += ":";
        *out += std::to_string(in.GetPort());
    }
}

/**
 * \brief Append fragment as string.
 */
void AppendFragmentAsString(const Uri& in, String* out, bool encode = false)
{
    assert(out);
    if (in.HasFragment()) {
        *out += "#";
        if (encode) {
            *out += Encode(in.GetFragment());
        } else {
            *out += in.GetFragment();
        }
    }
}

}  // namespace

String ToString(const Uri& uri, Uri::Part part, Allocator* alloc)
{
    return ToString(uri, part, false, alloc);
}

String ToString(const Uri& uri, Allocator* alloc)
{
    (void)alloc;
    return ToString(uri, Uri::Part::All);
}

String ToString(const Uri& uri, Uri::Part part, bool encode, Allocator* alloc)
{
    (void)alloc;
    String uri_string;
    uri_string.reserve(Uri::LENGTH_MAX);  // reserve a buffer up front to avoid re-allocations.

    if ((part & Uri::Part::Scheme) == Uri::Part::Scheme) {
        AppendSchemeAsString(uri, &uri_string, encode);
    }
    if ((part & Uri::Part::UserInfo) == Uri::Part::UserInfo) {
        AppendUserInfoAsString(uri, &uri_string, encode);
    }
    if ((part & Uri::Part::Host) == Uri::Part::Host) {
        AppendHostAsString(uri, &uri_string, encode);
    }
    if ((part & Uri::Part::Port) == Uri::Part::Port) {
        AppendPortAsString(uri, &uri_string);
    }
    if ((part & Uri::Part::Path) == Uri::Part::Path) {
        AppendPathAsString(uri, &uri_string, encode);
    }
    if ((part & Uri::Part::Query) == Uri::Part::Query) {
        AppendQueryAsString(uri, &uri_string, encode);
    }
    if ((part & Uri::Part::Fragment) == Uri::Part::Fragment) {
        AppendFragmentAsString(uri, &uri_string, encode);
    }
    return uri_string;
}

String ToString(Uri&& uri, Uri::Part part, Allocator* alloc)
{
    return ToString(uri, part, alloc);
}

String ToString(Uri&& uri, Allocator* alloc)
{
    return ToString(uri, alloc);
}

}  // namespace rest
}  // namespace apd
