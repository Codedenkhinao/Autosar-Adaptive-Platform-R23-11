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

#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <cerrno>
#include <cstring>
#include <unistd.h>
#include <cstdlib>

#include <linux/can.h>

#include "cll_processor/transceiver_task_queue.h"
#include "cll_processor/uds_on_can_link_processor.h"
#include "logging/logging.h"

T_PDU_ERROR
UDSonCANLinkProcessor::registerEventHandler(CllEventHandlerType eventHandler)
{
    canTpTransceiverTask_.registerEventHandler(std::move(eventHandler));
    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR
UDSonCANLinkProcessor::validateCtrlData(const PDU_COP_CTRL_DATA& pCopCtrlData)
{

    if (pCopCtrlData.NumSendCycles != 1) {
        return PDU_ERR_FCT_FAILED;
    }

    if (pCopCtrlData.NumReceiveCycles != 1) {
        return PDU_ERR_FCT_FAILED;
    }
    return PDU_STATUS_NOERROR;
}

const char* UDSonCANLinkProcessor::getDeviceName()
{
    const char* deviceName = getenv("UCM_DPDUAPI_DEVICE_NAME");
    if (!deviceName) {
        return defaultDeviceName_;
    }
    return deviceName;
}

T_PDU_ERROR UDSonCANLinkProcessor::connect(ComParamBuffer& comParams, URIDTable& uridTable)
{
    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::connect";
    auto P2MaxValue = comParams.getComParamByName("CP_P2Max");  // returns std::variant = ParamDataType

    // check that variant contains UNUM32 (PDU typedef)
    if (!std::holds_alternative<UNUM32>(P2MaxValue)) {
        PduApiLogger::LogError() << "UDSonCANLinkProcessor::connect comParams read "
                                    "error, P2MaxValue not found";
        return PDU_ERR_INVALID_PARAMETERS;  // to be clarified: not able to connect
    }

    if (uridTable.empty()) {
        PduApiLogger::LogError() << "UDSonCANLinkProcessor::connect uridTable read error";
        return PDU_ERR_FCT_FAILED;  // to be clarified: not able to connect
    }
    const auto& entry = uridTable[0];
    auto CanReqIdValue = entry.getComParamByName("CP_CanPhysReqId");
    auto CanRespIdValue = entry.getComParamByName("CP_CanRespUSDTId");
    const auto deviceName = getDeviceName();
    PduApiLogger::LogInfo() << "Using " << deviceName << " for communication";

    if (!std::holds_alternative<UNUM32>(CanReqIdValue) || !std::holds_alternative<UNUM32>(CanRespIdValue)) {
        PduApiLogger::LogError() << "UDSonCANLinkProcessor::connect uridTable read error";
        return PDU_ERR_FCT_FAILED;  // to be clarified: not able to connect
    }

    if ((socket_ = socket(PF_CAN, SOCK_DGRAM, CAN_ISOTP)) < 0) {
        PduApiLogger::LogError() << "UDSonCANLinkProcessor::connect socket error" << std::strerror(errno);
        return PDU_ERR_FCT_FAILED;  // to be clarified: not able to connect
    }
    addressData_.can_addr.tp.tx_id = std::get<UNUM32>(CanReqIdValue);
    addressData_.can_addr.tp.rx_id = std::get<UNUM32>(CanRespIdValue);
    addressData_.can_family = AF_CAN;
    addressData_.can_ifindex = if_nametoindex(deviceName);

    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::connect bind socket";
    if (bind(socket_, reinterpret_cast<sockaddr*>(&addressData_), sizeof(addressData_)) < 0) {
        close(socket_);
        PduApiLogger::LogError() << "UDSonCANLinkProcessor::connect bind error" << std::strerror(errno);
        return PDU_ERR_FCT_FAILED;
    }

    UNUM32 p2Max = std::get<UNUM32>(P2MaxValue);
    struct timeval tv;
    tv.tv_sec = static_cast<time_t>(p2Max / 1000u);
    tv.tv_usec = static_cast<suseconds_t>((p2Max % 1000u) * 1000u);

    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::setsockopt";
    if (setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof(tv)) < 0) {
        PduApiLogger::LogError() << "UDSonCANLinkProcessor::setsockopt error" << std::strerror(errno);
        close(socket_);
        return PDU_ERR_FCT_FAILED;  // to be clarified: not able to connect
    }
    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::connect configured socket timeout: " << std::to_string(tv.tv_sec)
                            << " sec and " << std::to_string(tv.tv_usec) << " usec";

    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::start";
    canTpTransceiverTask_.start(socket_);

    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR UDSonCANLinkProcessor::send(std::shared_ptr<ComPrimitive> cp)
{
    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::send";

    if (cp->getType() != PDU_COPT_SENDRECV) {
        return PDU_ERR_FCT_FAILED;
    }
    if (validateCtrlData(cp->getCtrlData()) != PDU_STATUS_NOERROR) {
        return PDU_ERR_FCT_FAILED;
    }

    cpQueue_.push_back(cp);

    return PDU_STATUS_NOERROR;
}

T_PDU_ERROR UDSonCANLinkProcessor::disconnect()
{
    PduApiLogger::LogInfo() << "UDSonCANLinkProcessor::disconnect";
    canTpTransceiverTask_.stop();
    close(socket_);
    return PDU_STATUS_NOERROR;
}
