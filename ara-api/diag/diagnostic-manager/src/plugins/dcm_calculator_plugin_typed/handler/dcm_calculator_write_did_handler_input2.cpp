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

#include "handler/dcm_calculator_write_did_handler_input2.h"

#include <algorithm>
#include <utility>

#include "ara/diag/uds_transport/protocol_types.h"
using ara::diag::uds_transport::ByteVector;
#include "definitions.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dcm_calculator_plugin_typed
{
namespace handler
{

dcm::service::DidHandler::ReadDidResult DcmCalculatorWriteDidHandler_Input2::HandleReadDid()
{
    // Middleware access
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        auto future = proxy->input2.Get();
        return SendData<Calculator_IO_Datatype>(future.get());
    } else {
        ReadDidResult result;
        result.error_code = dcm::service::DidStatus::kEDidHandlerNotAvailable;
        return result;
    }
}

dcm::service::DidHandler::WriteDidResult DcmCalculatorWriteDidHandler_Input2::HandleWriteDid(const ByteVector& data_rec)
{
    WriteDidResult result;
    auto proxy = proxy_owner_->GetProxy();
    if (proxy) {
        // Deserialize parameter
        Calculator_IO_Datatype data{0};
        for (size_t i(0); i < std::min(sizeof(Calculator_IO_Datatype), data_rec.size()); ++i) {
            SetByte(data, data_rec.at(data_rec.size() - i - 1), i);
        }

        // Set Field
        auto future = proxy->input2.Set(data);
        future.wait();

        // Signal OK
        result.error_code = dcm::service::DidStatus::kEDidNoError;
    } else {
        result.error_code = dcm::service::DidStatus::kEDidHandlerNotAvailable;
    }
    return result;
}

} /* namespace handler */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */
