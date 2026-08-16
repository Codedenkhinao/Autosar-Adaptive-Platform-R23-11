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

#include <iostream>
#include <net/if.h>
#include <ostream>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "cll_processor/cantp_transceiver_task.h"
#include "com_primitive/cop_event.h"
#include "logging/logging.h"

#include "ara/core/optional.h"

void CanTpTransceiverTask::start(int socket)
{
    PduApiLogger::LogInfo() << "CanTpTransceiverTask::start";
    socket_ = socket;
    task_ = std::thread(&CanTpTransceiverTask::run, this);
}

void CanTpTransceiverTask::stop()
{
    PduApiLogger::LogInfo() << "CanTpTransceiverTask::stop";
    cpQueue_.shutdown();
    if (task_.joinable()) {
        task_.join();
    }
}

T_PDU_ERROR CanTpTransceiverTask::registerEventHandler(ComLinkProcessor::CllEventHandlerType eventHandler)
{
    cllEventhandler_ = std::move(eventHandler);
    return PDU_STATUS_NOERROR;
}

void CanTpTransceiverTask::run()
{
    PduApiLogger::LogInfo() << "CanTpTransceiverTask::run Started";
    while (true) {
        // Get CP from queue
        ara::core::Optional<std::shared_ptr<ComPrimitive>> cp = cpQueue_.front_and_pop();
        PduApiLogger::LogInfo() << "CanTpTransceiverTask::run Woke up";

        if (cp) {
            cllEventhandler_(std::move(copEvent::createCoPStatusEvent(*cp, PDU_COPST_EXECUTING)));

            PduApiLogger::LogInfo() << "CanTpTransceiverTask::run Sending";
            int result = write(socket_, (*cp)->data().data(), (*cp)->data().size());

            if (result < 0) {
                PduApiLogger::LogError() << "CanTpTransceiverTask::run Sending failed!";
                cllEventhandler_(std::move(copEvent::createCoPErrorEvent(*cp, PDU_ERR_EVT_TX_ERROR)));
            } else {
                PduApiLogger::LogInfo() << "CanTpTransceiverTask::run Receiving";
                ara::core::Vector<UNUM8> recv_Buffer(CAN_TP_MAX_BUFSIZE);
                result = read(socket_, recv_Buffer.data(), CAN_TP_MAX_BUFSIZE);

                // TODO better error code handling!

                if (result < 0) {
                    PduApiLogger::LogError() << "CanTpTransceiverTask::run Receiving failed!";
                    cllEventhandler_(std::move(copEvent::createCoPErrorEvent(*cp, PDU_ERR_EVT_RX_TIMEOUT)));
                } else {
                    PduApiLogger::LogInfo()
                        << "CanTpTransceiverTask::run Received " << std::to_string(result) << " bytes";
                    cllEventhandler_(std::move(copEvent::createCoPResultEvent(*cp, recv_Buffer.data(), result)));
                }
            }
            cllEventhandler_(std::move(copEvent::createCoPStatusEvent(*cp, PDU_COPST_FINISHED)));
        } else {
            break;
        }
    }
    PduApiLogger::LogInfo() << "CanTpTransceiverTask::run Exiting";
}
