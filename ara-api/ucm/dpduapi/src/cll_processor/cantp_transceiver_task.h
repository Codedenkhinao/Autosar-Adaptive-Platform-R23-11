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

#ifndef CLL_PROCESSOR_CANTP_TRANCEIVER_TASK_H_
#define CLL_PROCESSOR_CANTP_TRANCEIVER_TASK_H_

#include <linux/can.h>
#include <thread>

#include "cll_processor/com_link_processor.h"
#include "cll_processor/transceiver_task_queue.h"
#include "com_primitive/com_primitive.h"

constexpr uint16_t CAN_TP_MAX_BUFSIZE = 5000u;

/// @brief Thread for sending/receiving using cantp over sockets
class CanTpTransceiverTask
{
public:
    CanTpTransceiverTask(TransceiverTaskQueue<std::shared_ptr<ComPrimitive>>& cpQueue)
        : cpQueue_(cpQueue){};

    ///@brief Starts Task
    ///@param socket socket used for communciation, must be initialized
    void start(int socket);

    ///@brief Stops Task
    void stop();

    ///@brief Register cll callback used to send event data
    ///@param eventHandler callback to register
    ///@return
    T_PDU_ERROR
    registerEventHandler(ComLinkProcessor::CllEventHandlerType eventHandler);

private:
    ///@brief Task routine:
    ///        - reading working queue
    ///        - sends comPrimitves
    ///        - receives data
    ///        - generates events
    void run();

    ///@brief socket used for comunication
    int socket_;

    ///@brief Thread object
    std::thread task_;

    ///@brief Queue with com primitives to be process by thread
    TransceiverTaskQueue<std::shared_ptr<ComPrimitive>>& cpQueue_;

    ///@brief Callback for thread used for events
    ComLinkProcessor::CllEventHandlerType cllEventhandler_;
};

#endif  // CLL_PROCESSOR_CANTP_TRANCEIVER_TASK_H_
