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

#include "dds1_test_app.h"

/// @file
/// @brief DDS1 test application.
/// @details Contains DDS test function.

namespace SYSTEMTEST
{
namespace FRAMEWORK
{
namespace DDS
{

/// @brief DDS1 test constructor.
/// @param ip_addr IP address.
/// @param port TCP port.
Dds01TestApp::Dds01TestApp(const std::string& ip_addr, const std::uint16_t port)
    : client(ip_addr, port)
{ }

/// @brief DDS1 test destructor.
Dds01TestApp::~Dds01TestApp()
{ }

/// @brief Send request to TCP server.
/// @param request Request to TCP server.
/// @return The result of sending.
/// true: success, false: fail
bool Dds01TestApp::Send(const std::string& request)
{
    bool ret{false};

    // Connect connection to UTA (DDS1 Test Application).
    ret = client.Connect();
    if (ret != true) {
        return false;
    }

    // Send request to UTA (DDS1 Test Application).
    ret = client.SendRequest(request);
    if (ret != true) {
        return false;
    }
    return true;
}

/// @brief Receive response from TCP server.
/// @param response Response from TCP server.
/// @return The result of receiving.
/// true: success, false: fail
bool Dds01TestApp::Receive(std::string& response)
{
    bool ret{false};

    // Receive response from UTA (DDS1 Test Application).
    ret = client.ReceiveResponse(response);
    if (ret != true) {
        return false;
    }

    // Disconnect connection to UTA (DDS1 Test Application).
    client.Disconnect();

    return true;
}

void Dds01TestApp::Disconnect()
{
    client.Disconnect();
}

} /* namespace DDS */
} /* namespace FRAMEWORK */
} /* namespace SYSTEMTEST */
