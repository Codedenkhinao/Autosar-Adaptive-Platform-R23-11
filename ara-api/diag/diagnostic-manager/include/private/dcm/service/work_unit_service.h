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

#ifndef SOURCE_DCM_SERVICE_WORK_UNIT_SERVICE_H_
#define SOURCE_DCM_SERVICE_WORK_UNIT_SERVICE_H_

#include <memory>

#include "ara/log/logger.h"

#include "common/work_unit.h"
#include "uds_transport/uds_message_ext.h"
#include "dcm/conversation/conversation.h"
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
 * \brief Class which represents an instance of a service for worker threads.
 */
class WorkUnitService : public common::WorkUnit
{
protected:
    /**
     * \brief The service processor the work unit shall execute.
     */
    ara::diag::ServiceProcessor::Ptr service_processor_;

    /**
     * \brief The conversation context of the work unit.
     */
    conversation::Conversation::Ptr conversation_;

    /**
     * \brief The request message.
     */
    ara::diag::uds_transport::UdsMessageExt message_;

public:
    /**
     * \brief A shared pointer to a WorkUnitService object.
     */
    typedef std::shared_ptr<WorkUnitService> Ptr;

    /**
     * \brief The constructor of WorkUnitService.
     *
     * \param service_processor The service processor the work unit shall execute.
     * \param conversation The conversation context of the workunit.
     * \param request_handle The request handle of the workunit.
     * \param message The request message.
     */
    WorkUnitService(ara::diag::ServiceProcessor::Ptr service_processor,
        conversation::Conversation::Ptr conversation,
        const ara::diag::uds_transport::UdsMessageExt& message,
        const unsigned request_handle);

    virtual ~WorkUnitService() = default;

    void Run() override;
    void PrintToStream(ara::log::LogStream& stream) const override;

    /**
     * \brief Compare whether all fields of this object and the given other contain identical data.
     *
     * For pointer fields, compares the pointers. For data fields, compares the data using the respective operator==.
     */
    bool MemberCompare(const WorkUnitService& other) const;

    /**
     * \brief Return a const reference to the contained message object.
     */
    const ara::diag::uds_transport::UdsMessageExt& GetMessage() const
    {
        return message_;
    }

private:
    /**
     * \brief Request handle of the work unit service
     */
    const unsigned request_handle_;

    /**
     * \brief returns an overall response from manufacturer indications and service processor
     *
     * \return the resulting response
     *
     * \uptrace{SWS_DM_00096}
     * \uptrace{SWS_DM_00097}
     * \uptrace{SWS_DM_00106}: Manufacturer Permission Check is realized via plugin concept.
     * \uptrace{SWS_DM_00108}: Supplier Permission Check is realized via plugin concept.
     */
    ara::diag::ServiceProcessor::Response GetResponse(void);
};

} /* namespace service */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */

#endif /* SOURCE_DCM_SERVICE_WORK_UNIT_SERVICE_H_ */
