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

#ifndef PLUGINS_RAWUDS_HANDLER_RAW_ROUTINE_HANDLER_H_
#define PLUGINS_RAWUDS_HANDLER_RAW_ROUTINE_HANDLER_H_

#include <memory>

#include "ara/diag/routineservice_proxy.h"
#include "uds/session_type.h"
#include "dcm/service/processors/routine_handler.h"
#include "common/proxy_owner.h"

namespace ara
{
namespace diag
{
namespace plugins
{
namespace raw_uds
{
namespace handler
{

/**
 * \brief RoutineHandler for ara::diag::RawDiagnosticTargetApplication
 */
class RawRoutineHandler : public dcm::service::RoutineHandler
{
    using Proxy = ara::diag::proxy::RoutineServiceProxy;

public:
    explicit RawRoutineHandler(uint16_t routine_id, uint16_t cmw_identifier_tuple);
    virtual ~RawRoutineHandler() = default;

    RoutineResult HandleStart(const uds_transport::ByteVector& request) override;
    RoutineResult HandleStop(const uds_transport::ByteVector& request) override;
    RoutineResult HandleRequestResult(const uds_transport::ByteVector& request) override;
    RoutineResult ChkStartRoutineServiceRequestValid(const uds_transport::ByteVector& request) override;
    RoutineResult ChkStopRoutineServiceRequestValid(const uds_transport::ByteVector& request) override;
    bool IsRoutineSupportedInSession(const ara::diag::uds::SessionType session) override;
    bool IsSubFunctionSupported(dcm::service::RoutineServiceSubFunction sub_function) override;

protected:
    std::shared_ptr<ProxyOwner<Proxy>> proxy_owner_;
};

} /* namespace handler */
} /* namespace raw_uds */
} /* namespace plugins */
} /* namespace diag */
} /* namespace ara */

#endif /* PLUGINS_RAWUDS_HANDLER_RAW_ROUTINE_HANDLER_H_ */
