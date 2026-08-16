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

#ifndef PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_WRITE_DID_HANDLER_INPUT1_H_
#define PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_WRITE_DID_HANDLER_INPUT1_H_

#include "handler/dcm_calculator_write_did_handler_input.h"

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
 * \brief Read-Write DidHandler for the input1 value of ara::diag::example::InputValueInterface
 */
class DcmCalculatorWriteDidHandler_Input1 : public DcmCalculatorWriteDidHandler_Input
{
public:
    using DcmCalculatorWriteDidHandler_Input::DcmCalculatorWriteDidHandler_Input;
    virtual ~DcmCalculatorWriteDidHandler_Input1() = default;

    ReadDidResult HandleReadDid() override;
    WriteDidResult HandleWriteDid(const uds_transport::ByteVector& data_rec) override;
};

} /* namespace handler */
} /* namespace dcm_calculator_plugin_typed */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif /* PLUGINS_DCMCALCULATORPLUGINTYPED_HANDLER_DCM_CALCULATOR_WRITE_DID_HANDLER_INPUT1_H_ */
