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

#ifndef SOURCE_DCM_SERVICE_SERVICE_DISPATCH_TABLE_H_
#define SOURCE_DCM_SERVICE_SERVICE_DISPATCH_TABLE_H_

#include "ara/core/map.h"

#include "uds/uds_services.h"
#include "common/service_processor.h"

namespace ara
{
namespace diag
{
namespace dcm
{
namespace service
{

/**
 * \brief Class for service dispatching.
 */
class ServiceDispatchTable
{
public:
    /**
     * \brief Type for a entry of the service dispatch table.
     */
    typedef struct
    {
        ara::diag::ServiceProcessor::Ptr processor; /**< \brief The service processor of this entry. */
    } Entry;

    /**
     * \brief A map of service entries.
     */
    typedef ara::core::Map<uint8_t, Entry> ServiceMap;

protected:
    /**
     * \brief The actual Service Table.
     */
    ServiceMap service_map_;

    /**
     * \brief A special ServiceProcessor that sends "Service not supported" responses.
     */
    ara::diag::ServiceProcessor::Ptr service_not_supported_processor_;

public:
    ServiceDispatchTable();
    virtual ~ServiceDispatchTable() = default;

    /**
     * \brief Register a new Service Processor in this ServiceDispatchTable.
     *
     * \param processor The new Service Processor to register.
     */
    virtual void AddServiceProcessor(const ara::diag::uds::UdsServices sid, ara::diag::ServiceProcessor::Ptr processor);

    /**
     * \brief Return a Service Processor for the specified Service ID.
     * If Service ID is not supported, return the NotSupportedServiceProcessor.
     *
     * \param message The Uds message containing the Service ID.
     *
     * \uptrace{SWS_DM_00099}
     */
    virtual ara::diag::ServiceProcessor::Ptr GetServiceProcessor(const ara::diag::uds::UdsServices sid) const;
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif  // SOURCE_DCM_SERVICE_SERVICE_DISPATCH_TABLE_H_
