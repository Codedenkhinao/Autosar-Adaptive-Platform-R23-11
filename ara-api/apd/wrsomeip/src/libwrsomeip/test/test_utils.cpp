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

#include "wrsomeip/someipUtil.h"

#include "gtest/gtest.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

TEST(UtilsTest, GetIpStr_IPv4_Works)
{
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = 42;
    addr.sin_addr.s_addr = htonl(0x7f000001);

    char buf[128];
    char* p = someipGetIpStr(reinterpret_cast<struct sockaddr*>(&addr), buf, 128);
    EXPECT_EQ(p, &buf[0]);
    EXPECT_STREQ(p, "127.0.0.1");
}

TEST(UtilsTest, GetIpStr_IPv4BufferTooSmall_ReturnsNull)
{
    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = 42;
    addr.sin_addr.s_addr = htonl(0x7f000001);

    char buf[8];
    char* p = someipGetIpStr(reinterpret_cast<struct sockaddr*>(&addr), buf, 8);
    EXPECT_EQ(p, nullptr);
}
