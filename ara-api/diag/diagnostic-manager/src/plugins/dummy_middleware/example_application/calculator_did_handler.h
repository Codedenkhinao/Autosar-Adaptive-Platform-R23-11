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

#ifndef PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_DID_HANDLER_H_
#define PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_DID_HANDLER_H_

#include <algorithm>

#include "ara/diag/uds_transport/protocol_types.h"
#include "common/multi_byte_type.h"
#include "uds/session_type.h"
#include "dcm/service/processors/did_handler.h"
#include "middleware/skeleton_stub.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace dummy_middleware
{
namespace example_application
{

/**
 * \brief Example implementation of an application which provides read/write of an data identifier.
 */
template <typename ValueType>
class CalculatorDidHandler
    : public dcm::service::DidHandler
    , public plugins::dummy_middleware::middleware::SkeletonStub
{
    using SessionType = ara::diag::uds::SessionType;

public:
    WriteDidResult HandleWriteDid(const uds_transport::ByteVector& data_rec)
    {
        WriteDidResult result = {dcm::service::kEDidNotFound};
        for (size_t index(0); index < std::min(data_rec.size(), sizeof(ValueType)); ++index) {
            SetByte(value_, data_rec[index], sizeof(ValueType) - 1 - index);
        }
        result.error_code = dcm::service::kEDidNoError;
        return result;
    }

    ReadDidResult HandleReadDid()
    {
        ReadDidResult res;
        res.data_rec.reserve(sizeof(ValueType));
        for (size_t index(0); index < sizeof(ValueType); ++index) {
            res.data_rec.push_back(GetByte(value_, sizeof(ValueType) - 1 - index));
        }
        res.error_code = dcm::service::kEDidNoError;
        return res;
    }

    bool IsReadDidSupportedInSession(const SessionType session) const
    {
        switch (session) {
        case SessionType::kDefault:
        case SessionType::kExtendedDiagnostic:
        case SessionType::kProgramming: {
            return true;
        } break;

        default: {
            return false;
        }
        }
    }

    bool IsWriteDidSupportedInSession(const SessionType session) const
    {
        switch (session) {
        case SessionType::kDefault:
        case SessionType::kExtendedDiagnostic:
        case SessionType::kProgramming: {
            return true;
        } break;

        default: {
            return false;
        }
        }
    }

    size_t GetDataSize() const
    {
        return sizeof(value_);
    }

    WriteDidResult IsDataRecordValid(const uds_transport::ByteVector& data_record) const override
    {
        return WriteDidResult{dcm::service::DidStatus::kEDidNoError};
    }

    /**
     * \brief Constructor for the CalculatorDidHandler.
     * \param data_id identifier of the data item.
     * \param value the value that is used for this DID.
     */
    CalculatorDidHandler(uint16_t data_id, ValueType& value)
        : DidHandler(data_id)
        , value_(value)
    { }

private:
    /**
     * \brief Reference of the value that is used for this DID.
     */
    ValueType& value_;
};

} /* namespace example_application */
} /* namespace dummy_middleware */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif  // PLUGINS_DUMMYMIDDLEWARE_EXAMPLEAPPLICATION_CALCULATOR_DID_HANDLER_H_
