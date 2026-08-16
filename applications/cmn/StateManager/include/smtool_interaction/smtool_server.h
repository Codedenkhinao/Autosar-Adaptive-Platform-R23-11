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

#ifndef APD_SM_SMTOOL_SERVER_H_
#define APD_SM_SMTOOL_SERVER_H_

#include "smtool_cmd_handler.h"
#include "smtool_definitions.h"

#include <atomic>
#include <thread>

namespace apd
{
namespace sm
{

class SmtoolServer
{
public:
    SmtoolServer() = default;
    ~SmtoolServer();

    SmtoolServer(const SmtoolServer&) = delete;
    SmtoolServer& operator=(const SmtoolServer&) = delete;
    SmtoolServer(SmtoolServer&&) = delete;
    SmtoolServer& operator=(SmtoolServer&&) = delete;

    void Run();

private:
    void CloseAndRemovePipe(const char* pipePath, int& pipeFd);
    ara::core::String ReadMessage();
    void WriteMessage(const ara::core::String& message);

    void ListenerThreadFunc();
    void OpenOutputPipe();
    void CloseOutputPipe();

    std::thread listenerThread_;
    std::atomic_bool isRunning_ = {false};
    int inputPipeFd_ = kInvalidFileDescriptor;
    int outputPipeFd_ = kInvalidFileDescriptor;
    SmtoolCommandHandler commandHandler_;
};

}  // namespace sm
}  // namespace apd

#endif  // APD_SM_SMTOOL_SERVER_H_
