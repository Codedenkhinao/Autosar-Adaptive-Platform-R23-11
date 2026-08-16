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

#ifndef TEST_STUB_DID_HANDLER_H_
#define TEST_STUB_DID_HANDLER_H_

#include "ara/diag/uds_transport/protocol_types.h"
#include "uds/session_type.h"
#include "dcm/service/processors/did_handler.h"

namespace ara
{
namespace diag
{
namespace test
{

class DidHandlerStub : public ara::diag::dcm::service::DidHandler
{
public:
    using DidHandler::DidHandler;
    virtual ~DidHandlerStub() = default;

    using DidStatus = ara::diag::dcm::service::DidStatus;

    ReadDidResult HandleReadDid() override
    {
        return {DidStatus::kEDidNoError, {}};
    }
    WriteDidResult HandleWriteDid(const ara::diag::uds_transport::ByteVector& /*data_rec*/) override
    {
        return {DidStatus::kEDidNoError};
    }
    WriteDidResult IsDataRecordValid(const ara::diag::uds_transport::ByteVector& /*data_record*/) const override
    {
        return {DidStatus::kEDidNoError};
    }
    bool IsReadDidSupportedInSession(const ara::diag::uds::SessionType /*session*/) const override
    {
        return true;
    }
    bool IsWriteDidSupportedInSession(const ara::diag::uds::SessionType /*session*/) const override
    {
        return true;
    }
    size_t GetDataSize() const override
    {
        return 0;
    }
};

}  // namespace test
}  // namespace diag
}  // namespace ara

#endif  // TEST_STUB_DID_HANDLER_H_
