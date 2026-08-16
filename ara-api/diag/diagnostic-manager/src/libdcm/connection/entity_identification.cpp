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

#include "dcm/connection/entity_identification.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>

#include "dcm/connection/do_ip_constants.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

bool EntityIdentification::GetEntityIdentification(const int givenSocket, ara::diag::uds_transport::ByteVector& eid)
{
    bool success = false;
    struct sockaddr_in socketAddress;
    socklen_t socketAddressLength = sizeof(socketAddress);
    struct ifaddrs *currentInterface, *firstInterface;

    try {
        int sockNameResult
            = getsockname(givenSocket, reinterpret_cast<sockaddr*>(&socketAddress), &socketAddressLength);
        if ((getifaddrs(&firstInterface) == 0) && (sockNameResult == 0)) {
            for (currentInterface = firstInterface; currentInterface != nullptr;
                 currentInterface = currentInterface->ifa_next) {
                if (currentInterface->ifa_addr == nullptr) {
                    continue;
                }

                if (currentInterface->ifa_addr->sa_family == AF_INET) {
                    if ((currentInterface->ifa_flags & IFF_LOOPBACK)
                        || (strcmp("lo", currentInterface->ifa_name) == 0)) {
                        continue;
                    }

                    struct sockaddr_in* currentSocketAddress
                        = reinterpret_cast<struct sockaddr_in*>(currentInterface->ifa_addr);
                    if (socketAddress.sin_addr.s_addr == currentSocketAddress->sin_addr.s_addr) {
                        struct ifreq macBuffer;
                        strcpy(macBuffer.ifr_name, currentInterface->ifa_name);  // NOLINT

                        auto ioctl_result = ioctl(givenSocket, SIOCGIFHWADDR, &macBuffer);
                        if (ioctl_result == 0) {
                            eid.clear();
                            constexpr int kMacLength = 6;
                            for (int i = 0; i < kMacLength; i++) {
                                eid.push_back(macBuffer.ifr_hwaddr.sa_data[i]);
                            }

                            success = true;
                            break;
                        }  // else continue
                    }
                }
            }

            freeifaddrs(firstInterface);
        }
    } catch (...) {
        success = false;
    }

    if (!success) {
        // We did not find an interface with givenIp, or other errors occured.
        //   -> Return some kind of error
        // default value should be returned
        FillBufferWithInvalidValue(eid);
    }

    return success;
}

void EntityIdentification::FillBufferWithInvalidValue(ara::diag::uds_transport::ByteVector& eid)
{
    // Init with default values as of table 40 of ISO:13400-2:2012
    eid.clear();
    eid.reserve(doip::kDefaultEntityIdentification.size());
    std::copy(
        doip::kDefaultEntityIdentification.begin(), doip::kDefaultEntityIdentification.end(), std::back_inserter(eid));
}

}  // namespace connection
}  // namespace dcm
}  // namespace diag
}  // namespace ara
