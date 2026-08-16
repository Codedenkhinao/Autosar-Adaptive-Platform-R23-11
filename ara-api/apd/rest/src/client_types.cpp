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
#include "apd/rest/client_types.h"
#include <iostream>

namespace apd
{
namespace rest
{

Request::Request(RequestMethod met, const Uri& uri)
    : header_(met, uri)
    , obj_(ogm::Object::Make())
{ }

Request::Request(RequestMethod met, Uri&& uri)
    : header_(met, std::move(uri))
    , obj_(ogm::Object::Make())
{ }
Request::Request(RequestMethod met, const Uri& uri, const Pointer<ogm::Object>& obj)
    : header_(met, uri)
    , obj_(apd::rest::ogm::Copy(obj))
{ }

Request::Request(RequestMethod met, Uri&& uri, const Pointer<ogm::Object>& obj)
    : header_(met, uri)
    , obj_(apd::rest::ogm::Copy(obj))
{ }
Request::Request(RequestMethod met, const Uri& uri, Pointer<ogm::Object>&& obj)
    : header_(met, uri)
    , obj_(std::move(obj))
{ }
Request::Request(RequestMethod met, Uri&& uri, Pointer<ogm::Object>&& obj)
    : header_(met, std::move(uri))
    , obj_(std::move(obj))
{ }

RequestHeader& Request::GetHeader()
{
    return header_;
}

const RequestHeader& Request::GetHeader() const
{
    return header_;
}

const ReplyHeader& Reply::GetHeader() const
{
    return header_;
}

Task<ogm::Object const&> Reply::GetObject() const
{
    std::future<ogm::Object const&> get_object_ft
        = std::async([this]() -> ogm::Object const& { return *boost::get<Pointer<ogm::Object>>(obj_); });
    Task<ogm::Object const&> get_object(std::move(get_object_ft));
    return get_object;
}

Task<Pointer<ogm::Object>> Reply::ReleaseObject()
{
    std::promise<Pointer<ogm::Object>> release_pr;
    Task<Pointer<ogm::Object>> release_object(release_pr.get_future());
    release_pr.set_value(std::move(boost::get<Pointer<ogm::Object>>(obj_)));
    return release_object;
}

Task<Pointer<String>> Reply::ReleaseBinary()
{
    std::promise<Pointer<String>> release_pr;
    Task<Pointer<String>> release_object(release_pr.get_future());
    release_pr.set_value(std::move(boost::get<Pointer<String>>(obj_)));
    return release_object;
}

}  // namespace rest
}  // namespace apd
