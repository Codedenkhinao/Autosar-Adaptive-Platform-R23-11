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
#include "apd/rest/client.h"

#include <system_error>
#include <utility>

#include "apd/rest/client_interface.h"
#include "apd/rest/cpp14_backport.h"
#include "apd/rest/endpoint.h"
#include "apd/rest/httpclient.h"
#include "apd/rest/ogm/object.h"

namespace apd
{
namespace rest
{

Client::Client(const String& conf_id, Allocator* alloc)
    : client_(apd::rest::language::make_unique<HttpClient>(conf_id))
    , error_()
    , error_observer_()
{
    (void)alloc;
}

Task<void> Client::Stop(ShutdownPolicy policy)
{
    return client_->Stop(policy);
}

Task<Pointer<Reply>> Client::Send(const Request& req)
{
    return client_->Send(req);
}

Task<Event> Client::Subscribe(const Uri& uri,
    EventPolicy policy,
    duration_t time,
    const Function<NotificationHandlerType>& notify,
    const Function<SubscriptionStateHandlerType>& state)
{
    return client_->Subscribe(uri, policy, time, notify, state);
}

std::error_code Client::GetError() const noexcept
{
    return error_;
}

void Client::SetError(std::error_code error)
{
    error_ = error;
    if (error_observer_) {
        error_observer_(error_);
    }
}

void Client::ObserveError(const Function<void(std::error_code)>& hnd)
{
    error_observer_ = hnd;
}

}  // namespace rest
}  // namespace apd
