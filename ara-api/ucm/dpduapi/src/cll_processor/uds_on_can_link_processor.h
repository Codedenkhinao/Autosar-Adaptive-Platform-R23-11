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

#ifndef CLL_PROCESSOR_UDS_ON_CAN_LINK_PROCESSOR_H_
#define CLL_PROCESSOR_UDS_ON_CAN_LINK_PROCESSOR_H_

#include "cantp_transceiver_task.h"
#include "cll_processor/com_link_processor.h"

/// @brief ComLinkProcessor for UDS on CAN communication
class UDSonCANLinkProcessor : public ComLinkProcessor
{
public:
    UDSonCANLinkProcessor()
        : canTpTransceiverTask_(cpQueue_){};
    ~UDSonCANLinkProcessor() = default;

    /// @copybrief ComLinkProcessor::registerEventHandler()
    /// @copydetails ComLinkProcessor::registerEventHandler()
    T_PDU_ERROR registerEventHandler(CllEventHandlerType eventHandler) override;

    /// @copybrief ComLinkProcessor::connect()
    /// @copydetails ComLinkProcessor::connect()/
    T_PDU_ERROR connect(ComParamBuffer& comParams, URIDTable& uridTable) override;

    /// @copybrief ComLinkProcessor::Send()
    /// @copydetails ComLinkProcessor::Send()
    T_PDU_ERROR send(std::shared_ptr<ComPrimitive> cp) override;

    /// @copybrief ComLinkProcessor::disconnect()
    /// @copydetails ComLinkProcessor::disconnect()
    T_PDU_ERROR disconnect() override;

private:
    /// @brief Validate ctrl data
    /// @param pCopCtrlData ctrl data to validate
    /// @return PDU_ERR_FCT_FAILED if data is invalid, PDU_STATUS_NOERROR if valid
    T_PDU_ERROR validateCtrlData(const PDU_COP_CTRL_DATA& pCopCtrlData);

    /// @brief Returns the device name set with the env. variable
    /// @return device name set by env. variable otherwise "can0" as default value
    const char* getDeviceName();

    /// @brief Flag for CAN or CAN FD
    bool canFd_;

    /// @brief Address data structure containing CAN src and dst address
    struct sockaddr_can addressData_;

    /// @brief socket used for can communication
    int socket_;

    /// @brief Default interface name used for communication
    const char* defaultDeviceName_ = {"can0"};

    /// @brief Commmuncation queue between Send/Recv task and send method
    TransceiverTaskQueue<std::shared_ptr<ComPrimitive>> cpQueue_;

    /// @brief Send/Recv task
    CanTpTransceiverTask canTpTransceiverTask_;
};

#endif  // CLL_PROCESSOR_UDS_ON_CAN_LINK_PROCESSOR_H_
