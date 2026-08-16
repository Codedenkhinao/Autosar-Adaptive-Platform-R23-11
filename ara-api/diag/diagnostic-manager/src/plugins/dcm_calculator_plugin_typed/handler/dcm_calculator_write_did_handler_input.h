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

#ifndef PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_WRITE_DID_HANDLER_INPUT_H_
#define PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_WRITE_DID_HANDLER_INPUT_H_

#include <memory>

#include "ara/diag/example/inputvalueinterface_proxy.h"
#include "common/multi_byte_type.h"
#include "dcm/service/processors/did_handler.h"
#include "common/proxy_owner.h"
#include "uds/session_type.h"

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

/**
 * \brief Base class for Read-Write DidHandler implementations for ara::diag::example::InputValueInterface
 */
class DcmCalculatorWriteDidHandler_Input : public dcm::service::DidHandler
{
    using Proxy = ara::diag::example::proxy::InputValueInterfaceProxy;

public:
    explicit DcmCalculatorWriteDidHandler_Input(uint16_t data_id, std::shared_ptr<ProxyOwner<Proxy>> proxy_owner);
    virtual ~DcmCalculatorWriteDidHandler_Input() = default;

    WriteDidResult IsDataRecordValid(const uds_transport::ByteVector& data_record) const override;
    bool IsReadDidSupportedInSession(const ara::diag::uds::SessionType session) const override;
    bool IsWriteDidSupportedInSession(const ara::diag::uds::SessionType session) const override;
    size_t GetDataSize() const override;

protected:
    std::shared_ptr<ProxyOwner<Proxy>> proxy_owner_;
    template <class DataType>
    dcm::service::DidHandler::ReadDidResult SendData(const DataType& value)
    {
        // Middleware access
        ReadDidResult result;
        result.error_code = dcm::service::DidStatus::kEDidNoError;
        result.data_rec.resize(sizeof(DataType));
        for (size_t i(0); i < sizeof(DataType); ++i) {
            result.data_rec[i] = GetByte(value, sizeof(DataType) - i - 1);
        }
        return result;
    }
};

} /* namespace handler */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_WRITE_DID_HANDLER_INPUT_H_
