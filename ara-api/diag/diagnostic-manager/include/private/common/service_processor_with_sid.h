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

#ifndef ARA_DIAG_COMMON_SERVICE_PROCESSOR_WITH_SID_H_
#define ARA_DIAG_COMMON_SERVICE_PROCESSOR_WITH_SID_H_

#include <memory>
#include <set>
#include "ara/core/string.h"

#include "boost/property_tree/ptree_fwd.hpp"

#include "service_processor.h"
#include "service_processor_session_support.h"
#include "ara/log/logger.h"
#include "uds_transport/uds_message_ext.h"
#include "uds/session_type.h"
#include "uds/uds_services.h"
#include "dcm/conversation/conversation.h"

namespace ara
{
namespace diag
{

/// @brief Definition of service id byte length
static const uint8_t kServiceIdentifierLength = 1;

/**
 * \brief Definition of subfunction id byte length
 */
static const uint8_t kSubfunctionIdentifierLength = 1;

/**
 * \brief Base class for all supported service processors.
 */
class ServiceProcessorWithSid : public ara::diag::ServiceProcessor
{
public:
    /**
     * \brief A shared pointer to a ServiceProcessorWithSid object.
     */
    typedef std::shared_ptr<ServiceProcessorWithSid> Ptr;

    /**
     * \brief A set of SessionType. The set will contain the sessions for which the service processors are available.
     */
    /**
     * \brief Constructor of ServiceProcessorWithSid.
     *
     * \param service_processor_name The Human-Readable name of this service processor.
     * \param supported_sid The service id the ServiceProcessorWithSid is for.
     * \param config The configuration object.
     * \param is_response_pending_handling_active Is response pending activity needed for this service.
     * \param session_support A delegate object that is queried by IsServiceSupportedInActiveSession
     */
    ServiceProcessorWithSid(const ara::core::String& service_processor_name,
        const ara::diag::uds::UdsServices supported_sid,
        const boost::property_tree::ptree& config,
        const bool is_response_pending_handling_active)
        : ServiceProcessor(service_processor_name, is_response_pending_handling_active)
        , supported_sid_(supported_sid)
        , session_support_(new ServiceProcessorSessionSupport())
        , log_(ara::log::CreateLogger("DCMS", "dcm service context"))
    {
        session_support_->ParseConfig(config, service_processor_name);
    }

    virtual ~ServiceProcessorWithSid() = default;

    /**
     * \brief Verify if the message is valid to be handled by this ServiceProcessor.
     *
     * Throws an std::runtime_error, if the message is invalid.
     */
    inline void CheckSid(const ara::diag::uds_transport::UdsMessageExt& message) const
    {
        if (message.GetRequestSid().value_or(0) != supported_sid_) {
            throw std::runtime_error("Incorrect SID in ServiceProcessor");
        }
    }
    /**
     * \brief Perform generic parameter checks on the message and forward the call to HandleMessage, if the checks
     * succeed.
     *
     * \return A response containing either an error message or the response by HandleMessage().
     *
     * \uptrace{SWS_DM_00101}
     * \uptrace{SWS_DM_00102}
     */
    Response CheckAndHandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        ara::diag::dcm::conversation::Conversation& conversation) override;

    /**
     * \brief Check if the overall service is supported in current session.
     *
     * Particular sub-function might still be unsupported
     */
    virtual bool IsServiceSupportedInActiveSession(const ara::diag::uds::SessionType& session) const;
    /**
     * \brief Check if the sub-function is supported in current session.
     */
    virtual bool IsServiceSubfunctionSupportedInActiveSession(const ara::diag::uds::SessionType& session,
        const unsigned subFunction) const;

    /**
     * \brief Get the service id of the service processor.
     * \return The supported service id.
     */
    inline ara::diag::uds::UdsServices GetSid() const
    {
        return supported_sid_;
    }

    /**
     * \brief Check if the service has sub-functions or not
     */
    virtual inline bool HasSubFunctions() const
    {
        return false;
    }

protected:
    /**
     * \brief Process a UDS message.
     *
     * \param message The Uds message specifying the request to be executed.
     * \param conversation The conversation context.
     * \return The UDS Response message.
     */
    virtual Response HandleMessage(const ara::diag::uds_transport::UdsMessageExt& message,
        ara::diag::dcm::conversation::Conversation& conversation)
        = 0;

    /**
     * \brief The Service ID handled by this Service Processor.
     */
    const ara::diag::uds::UdsServices supported_sid_;

private:
    /**
     * \brief Pointer to the delegate for determining whether the SID is valid in the current session.
     */
    std::unique_ptr<ServiceProcessorSessionSupport> session_support_;

    /*
     * \brief logging context instance
     */
    ara::log::Logger& log_;
};

} /* namespace diag */
} /* namespace ara */

#endif /* ARA_DIAG_COMMON_SERVICE_PROCESSOR_WITH_SID_H_ */
