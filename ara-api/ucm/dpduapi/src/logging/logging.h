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

#ifndef LOGGING_LOGGING_H_
#define LOGGING_LOGGING_H_

#include <iostream>
#include <memory>
#include <string_view>

class LogStreamImpl;

class LogInfoStream
{
public:
    LogInfoStream();
    ~LogInfoStream();
    LogInfoStream& operator<<(const std::string_view value);

private:
    std::unique_ptr<LogStreamImpl> pImpl_;
};

class LogErrorStream
{
public:
    LogErrorStream();
    ~LogErrorStream();
    LogErrorStream& operator<<(const std::string_view value);

private:
    std::unique_ptr<LogStreamImpl> pImpl_;
};

namespace PduApiLogger
{

/// @brief Logs a info message
LogInfoStream LogInfo();

/// @brief Logs a error message
LogErrorStream LogError();

}  // namespace PduApiLogger

#endif  // LOGGING_PDU_API_LOGGING_H_
