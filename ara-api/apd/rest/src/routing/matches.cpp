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
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "apd/rest/routing/matches.h"
#include "apd/rest/routing/router.h"

namespace apd
{
namespace rest
{

Matches::Matches(Route& route, Pattern& uri_pattern)
{
    route_ = &route;
    Pattern route_pattern = route.GetPattern();
    route_pattern_ = route_pattern.GetPatternString();
    uri_pattern_ = uri_pattern.GetPatternString();
    CreateWildCardList();
}

void Matches::CreateWildCardList()
{
    std::size_t route_index = 1;
    for (std::size_t index = 1; index <= uri_pattern_.size() - 1; index++) {
        if (uri_pattern_[index] == "*") {  // * in uri_pattern
            wildcard_matches_.push_back(Match(route_pattern_[route_index++]));
        } else if (uri_pattern_[index] == "**") {  // ** in uri_pattern
            std::vector<StringView>::iterator itr_beg = route_pattern_.begin() + index;
            std::vector<StringView>::iterator itr_after;
            std::vector<StringView>::iterator itr_uri;
            if (uri_pattern_.size() == 1 || index == uri_pattern_.size()) {
                itr_beg = itr_beg + 1;
                itr_after = route_pattern_.end();
            } else {
                itr_after = find(route_pattern_.begin() + index, route_pattern_.end(), uri_pattern_[index + 1]);
                itr_uri = uri_pattern_.begin() + index + 1;
                for (; itr_after != route_pattern_.end();) {
                    bool is_itr_found = true;
                    std::vector<StringView>::iterator itr_temp = itr_after;
                    for (; itr_temp != route_pattern_.end() && itr_uri != uri_pattern_.end(); ++itr_temp, ++itr_uri) {
                        if (itr_uri + 1 != uri_pattern_.end() && itr_temp + 1 != route_pattern_.end()) {
                            if (*(itr_uri + 1) == "**") {  // Let it get handled in next cycle
                                break;
                            } else if (*(itr_uri + 1) != *(itr_temp + 1) && (*(itr_uri + 1) != "*")) {
                                is_itr_found = false;  // Change the itr_after position
                                break;
                            }
                        } else {
                            break;
                        }
                    }

                    if (is_itr_found == false) {  // Change the itr_after position
                        std::vector<StringView>::iterator itr_new = itr_after + 1;
                        itr_after = find(itr_new, route_pattern_.end(), uri_pattern_[index + 1]);
                        itr_uri = uri_pattern_.begin() + index + 1;
                    } else {
                        break;
                    }
                }
            }
            for (; itr_beg != itr_after; ++itr_beg) {  // Push characters in list
                wildcard_matches_.push_back(Match(*itr_beg));
                route_index++;
            }
        } else {
            route_index++;  // point to next element in route_pattern
        }
    }
}

std::size_t Matches::Count() const noexcept
{
    return wildcard_matches_.size();
}

const Match Matches::Get(std::size_t i) const noexcept
{
    if (i <= wildcard_matches_.size())
        return wildcard_matches_[i];
    else
        return Match("");
}

Matches::MatchRange Matches::Get() noexcept
{
    return MatchRange{wildcard_matches_.begin(), wildcard_matches_.end()};
}

Matches::ConstMatchRange Matches::Get() const noexcept
{
    return ConstMatchRange{wildcard_matches_.begin(), wildcard_matches_.end()};
}

const Route& Matches::GetRoute() const noexcept
{
    return *route_;
}
}  // namespace rest
}  // namespace apd
