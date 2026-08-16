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

#ifndef APD_SM_SMTOOL_COMMAND_HANDLER_H_
#define APD_SM_SMTOOL_COMMAND_HANDLER_H_

#include "em_facade.h"

namespace apd
{
namespace sm
{

class SmtoolCommandHandler
{
public:
    SmtoolCommandHandler() = default;
    ~SmtoolCommandHandler() = default;

    SmtoolCommandHandler(const SmtoolCommandHandler&) = delete;
    SmtoolCommandHandler& operator=(const SmtoolCommandHandler&) = delete;
    SmtoolCommandHandler(SmtoolCommandHandler&&) = delete;
    SmtoolCommandHandler& operator=(SmtoolCommandHandler&&) = delete;

    ara::core::String HandleCommand(const ara::core::String& messageReceived);

private:
    ara::core::String GetState(const ara::core::String& messageReceived, size_t dataOffset);
    ara::core::String GetFunctionGroups();
    ara::core::String GetFgsStates();

    static ara::core::StringView GetNextString(const ara::core::String& messageReceived, size_t startPosition);

    apd::sm::EmFacade emFacade_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_SMTOOL_COMMAND_HANDLER_H_
