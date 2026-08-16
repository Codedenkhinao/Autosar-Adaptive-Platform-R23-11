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
#include <cassert>

#include "apd/rest/ogm/copy.h"
#include "apd/rest/ogm/visit.h"

namespace apd
{

namespace rest
{

namespace ogm
{

namespace details
{

apd::rest::Pointer<Node> CopyImpl(const Node* u)
{
    Pointer<Node> p{};
    VisitImpl(
        cast<Node>(u),  // erase precise type
        [&p](const Field* u) { p.reset(Field::Make(u->GetName(), Copy(&u->GetValue())).release()); },
        [&p](const Int* u) { p.reset(Int::Make(u->GetValue()).release()); },
        [&p](const Real* u) { p.reset(Real::Make(u->GetValue()).release()); },
        [&p](const String* u) { p.reset(String::Make(u->GetValue()).release()); },
        [&p](const Uuid* u) { p.reset(Uuid::Make(u->GetValue()).release()); },
        [&p](const Uri* u) { p.reset(Uri::Make(u->GetValue()).release()); },
        [&p](const Array* u) {
            auto a = Array::Make();
            for (auto& e : u->GetValues()) {
                a->Append(Copy(&e));  // recurse
            }
            p.reset(a.release());
        },
        [&p](const Object* u) {
            auto o = Object::Make();
            for (auto& f : u->GetFields()) {
                o->Insert(Copy(&f));  // recurse
            }
            p.reset(o.release());
        });

    assert(p);
    return p;
}

}  // namespace details
}  // namespace ogm
}  // namespace rest
}  // namespace apd
