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
#include "apd/rest/routing/router.h"

#include <algorithm>
#include <initializer_list>
#include <vector>

namespace apd
{
namespace rest
{

Router::Router(Allocator* alloc)
{
    (void)alloc;
    routes_.reserve(kReservedRouteMemory);
}

Router::Router(std::initializer_list<Route> routes, Allocator* alloc)
{
    (void)alloc;
    routes_.reserve(routes.size());
    for (auto& route : routes) {
        routes_.emplace_back(route);
    }
}

Router& Router::InsertRoute(const Route& route)
{
    /* Check if route is already present, insert only when route not already present */
    if (std::find(routes_.begin(), routes_.end(), route) == routes_.end()) {
        /* route is not present */
        routes_.emplace_back(route);
    }
    return *this;
}

Router& Router::EmplaceRoute(RequestMethod requestMethod, Pattern pattern, const Function<RouteHandlerType>& handler)
{
    Route route(requestMethod, pattern, handler);
    InsertRoute(route);
    return *this;
}

void Router::operator()(const ServerRequest& req, ServerReply& rep) const
{
    bool found_route{false};
    bool call_default_handler{true};
    for (const auto& route : routes_) {
        if (Match(route, req)) {
            // Call route handler
            Route::Upshot upshot = route(req, rep);
            // Evaluate upshot value of the route handler
            switch (upshot) {
            case Route::Upshot::Accept:
                found_route = true;
                break;
            case Route::Upshot::Default:
                found_route = true;
                break;
            case Route::Upshot::Yield:
                // continue searching matching routes
                break;
            default: {
                // Nothing to do in here
            }
            }
            if (found_route) {
                // stop iterating over the routes
                call_default_handler = false;
                break;
            }
        }
    }
    if (call_default_handler) {
        handler_default_(req, rep);  // Throws exception std::bad_function_call if no default handler is set.
    }
}

Router& Router::SetDefaultHandler(const Function<RequestHandlerType>& handler)
{
    handler_default_ = handler;
    return *this;
}

std::size_t Router::RouteCount()
{
    return routes_.size();
}

bool Router::RemoveRoute(Route& route)
{
    bool success{false};
    auto found = std::find(routes_.begin(), routes_.end(), route);
    while (found != routes_.end()) {
        routes_.erase(found);
        found = std::find(routes_.begin(), routes_.end(), route);
        success = true;
    }
    return success;
}

void Router::Clear()
{
    routes_.clear();
}

bool Router::Match(const Route& route, const ServerRequest& req) const
{
    bool match{false};
    // first check the methods
    if ((route.GetMethod() & req.GetHeader().GetMethod()) != 0) {
        // then check whether the path patterns match
        Pattern pattern_req{req.GetHeader().GetUri().GetPath().GetAsString()};
        if (pattern_req == route.GetPattern()) {
            match = true;
        }
    }
    return (match);
}

}  // namespace rest
}  // namespace apd
