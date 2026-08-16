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

#include "boost/property_tree/ptree.hpp"

#include "gtest/gtest.h"

#include "ara/diag/uds_transport/protocol_handler.h"
using ara::diag::uds_transport::UdsTransportProtocolHandler;
#include "ara/diag/uds_transport/protocol_mgr.h"
using ara::diag::uds_transport::UdsTransportProtocolMgr;
#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ChannelID;
using ara::diag::uds_transport::UdsMessageConstPtr;
using ara::diag::uds_transport::UdsTransportProtocolHandlerID;
#include "general_test_helpers.h"
using ara::diag::common::StringToPropertyTree;
#include "connection/do_ip_protocol_mgr.h"
using ara::diag::dcm::connection::DoIpProtocolMgr;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace connection
{

class UdsTransportProtocolHandlerTestAccess : public UdsTransportProtocolHandler
{
public:
    explicit UdsTransportProtocolHandlerTestAccess(const UdsTransportProtocolHandlerID handler_id,
        UdsTransportProtocolMgr& protocol_mgr)
        : UdsTransportProtocolHandler(handler_id, protocol_mgr)
    { }
    virtual ~UdsTransportProtocolHandlerTestAccess()
    { }

    InitializationResult Initialize() override
    {
        return InitializationResult::kInitializeOk;
    }
    bool NotifyReestablishment(ChannelID /*channel_id*/) override
    {
        return true;
    }
    void Start() override
    { }
    void Stop() override
    { }
    void Transmit(UdsMessageConstPtr /*message*/, ChannelID /*channel_id*/) override
    { }
};

TEST(UdsTransportProtocolHandler, GetHandlerID)
{
    DoIpProtocolMgr protocol_mgr{};
    UdsTransportProtocolHandlerTestAccess udstph{42, protocol_mgr};
    EXPECT_EQ(42, udstph.GetHandlerID());
}

} /* namespace connection */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
