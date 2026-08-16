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

#ifndef DDS_TCP_STREAM_H_
#define DDS_TCP_STREAM_H_

#include <string>
#include <cstdint>
/// @file
/// @brief TCP stream read/write.
/// @details Contains TCP stream read/write functions.

namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DDS
{

/// @brief Class implementing TCP stream read/write functions.
/// TcpStream implementing function of read/write TCP stream.
class DDSTcpStream
{
public:
    /// @brief Read TCP stream until size that is indicated by byte.
    /// @param sockfd Socket file descriptor.
    /// @param line (out) line that was read.
    /// @return Size that really read.
    static std::int32_t Read(std::int32_t sockfd, std::string& line, const std::int32_t bytes);

    /// @brief Write message to TCP stream.
    /// @param sockfd Socket file descriptor.
    /// @param message Message that is written.
    /// @param length Message length.
    /// @return Result of writing message.
    /// true: success, false: fail
    static bool Write(std::int32_t sockfd, const std::string& message, std::uint32_t& length);
};

} /* namespace DDS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */

#endif  // DDS_TCP_STREAM_H_
