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

#include "dcm/service/service_dispatch_table.h"

#include <memory>

#include "service_not_supported_processor.h"
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "common/service_processor.h"
using ara::diag::ServiceProcessor;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

ServiceDispatchTable::ServiceDispatchTable()
    : service_not_supported_processor_(std::make_shared<ServiceNotSupportedProcessor>())
{ }

void ServiceDispatchTable::AddServiceProcessor(const UdsServices sid, ServiceProcessor::Ptr processor)
{
    if (service_map_.find(sid) != service_map_.end()) {
        throw std::invalid_argument("ServiceProcessor already set for SID");
    }
    Entry entry{processor};
    service_map_.insert(ServiceMap::value_type(sid, entry));
}

ServiceProcessor::Ptr ServiceDispatchTable::GetServiceProcessor(const UdsServices sid) const
{
    auto it(service_map_.find(sid));
    if (it != service_map_.end()) {
        return it->second.processor;
    } else {
        // Nothing found? -> Return the "Service not supported" processor
        return service_not_supported_processor_;
    }
}

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
