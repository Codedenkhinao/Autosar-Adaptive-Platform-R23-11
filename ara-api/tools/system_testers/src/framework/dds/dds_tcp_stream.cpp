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

#include <unistd.h>  // for read(), write()

#include "dds_tcp_stream.h"
#include "tester_utils.h"
/// @file
/// @brief TCP stream read/write.
/// @details Contains TCP stream read/write functions.

namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DDS
{

/// @brief Read TCP stream until find new line.
/// @param sockfd Socket file descriptor.
/// @param line (out) line that was read.
/// @param bytes Maximum read size.
/// @return Size that really read.
std::int32_t DDSTcpStream::Read(std::int32_t sockfd, std::string& line, const std::int32_t bytes)
{
    line.resize(bytes);

    std::int32_t index = 0;
    std::int32_t nread;
    nread = read(sockfd, reinterpret_cast<char*>(&line[index]), bytes);
    if (nread < 0) {
        T_UTILS_PRINT(" read error ");
        line.resize(index);

        return nread;
    } else if (nread == 0) {
        T_UTILS_PRINT(" no message ");
    }
    index += nread;
    line.resize(index);

    return index;
}

/// @brief Write message to TCP stream.
/// @param sockfd Socket file descriptor.
/// @param message Message that is written.
/// @param length Message length.
/// @return Result of writing message.
/// true: success, false: fail
bool DDSTcpStream::Write(std::int32_t sockfd, const std::string& message, std::uint32_t& length)
{
    std::int32_t nbytes = message.size();

    std::int32_t nwritten;
    nwritten = write(sockfd, message.c_str(), nbytes);
    if (nwritten <= 0) {
        length = 0;
        return false;  // error
    }

    length = nwritten;

    if (length != message.size()) {
        return false;
    }
    return true;
}

} /* namespace DDS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
