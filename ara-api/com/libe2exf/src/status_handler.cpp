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

#include "ara/core/map.h"
#include <memory>
#include <tuple>

#include <ara/com/e2exf/config.h>
#include <ara/com/e2exf/status_handler.h>
#include <ara/log/logger.h>
#include "ara/com/e2e/e2e_types.h"

#include "config_reader.h"

using ara::com::e2exf::ConfigurationFormat;
using ara::com::e2exf::DataIdentifier;

namespace
{

class StatusHandlerImpl
{
public:
    StatusHandlerImpl(const StatusHandlerImpl&) = delete;
    StatusHandlerImpl(StatusHandlerImpl&&) = delete;

    StatusHandlerImpl& operator=(const StatusHandlerImpl&) = delete;
    StatusHandlerImpl& operator=(StatusHandlerImpl&&) = delete;

    static StatusHandlerImpl& instance();

    bool Configure(const ara::core::String& bindingConfigurationPath,
        ConfigurationFormat bindingConfigurationFormat,
        const ara::core::String& e2exfConfigurationPath,
        ConfigurationFormat e2exfConfigurationFormat);

    ara::com::e2e::Result HandleCheckStatus(std::uint16_t serviceId,
        std::uint16_t instanceId,
        std::uint16_t eventId,
        ara::com::e2e::ProfileCheckStatus checkStatus);

private:
    bool configured_ = false;
    ara::core::Map<std::tuple<std::uint16_t, std::uint16_t, std::uint16_t>, DataIdentifier> mappingToDataId_;
    ara::core::Map<DataIdentifier, std::shared_ptr<ara::com::e2e::StateMachine>> stateMachines_;
    ara::log::Logger& logger_;

    StatusHandlerImpl();
};

StatusHandlerImpl& StatusHandlerImpl::instance()
{
    static StatusHandlerImpl theInstance;
    return theInstance;
}

StatusHandlerImpl::StatusHandlerImpl()
    : logger_(ara::log::CreateLogger("E2EStatusHandler", "E2E check status handler"))
{ }

bool StatusHandlerImpl::Configure(const ara::core::String& bindingConfigurationPath,
    ConfigurationFormat bindingConfigurationFormat,
    const ara::core::String& e2exfConfigurationPath,
    ConfigurationFormat e2exfConfigurationFormat)
{
    if (configured_) {
        logger_.LogError() << "Status handler was already configured, skipping";
        return false;
    }

    try {
        logger_.LogInfo() << "loading e2e mapping from: " << bindingConfigurationPath;
        mappingToDataId_ = LoadE2EDataIdMapping(bindingConfigurationPath, bindingConfigurationFormat);
        logger_.LogInfo() << "loading state machines from: " << e2exfConfigurationPath;
        stateMachines_ = LoadE2EStateMachines(e2exfConfigurationPath, e2exfConfigurationFormat);
    } catch (std::exception& e) {
        logger_.LogError() << "Failed to configure status handler due to: " << e.what();
        return false;
    }

    configured_ = true;
    return true;
}

ara::com::e2e::Result StatusHandlerImpl::HandleCheckStatus(std::uint16_t serviceId,
    std::uint16_t instanceId,
    std::uint16_t eventId,
    ara::com::e2e::ProfileCheckStatus checkStatus)
{
    logger_.LogInfo() << "Handle status for "
                      << " serviceId = " << serviceId << " instanceId = " << instanceId << " eventId = " << eventId
                      << " status = " << static_cast<std::uint16_t>(checkStatus);

    if (!configured_) {
        logger_.LogError() << "Status handler was not configured. E2E Protection is disabled";
        return ara::com::e2e::Result{
            ara::com::e2e::SMState::kStateMDisabled, ara::com::e2e::ProfileCheckStatus::kCheckDisabled};
    }

    // TODO: it needs to be specified and clarified which result we should return if data is unprotected
    auto mapping = mappingToDataId_.find(std::make_tuple(serviceId, instanceId, eventId));
    if (mapping == mappingToDataId_.end()) {
        logger_.LogError() << "No mapping data found, skipping real check.";
        return ara::com::e2e::Result{};
    }

    auto stateMachine = stateMachines_.find(mapping->second);
    if (stateMachine == stateMachines_.end()) {
        logger_.LogError() << "No state machine found, skipping real check.";
        return ara::com::e2e::Result{};
    }

    ara::com::e2e::SMState state;
    stateMachine->second->Check(checkStatus, state);

    logger_.LogInfo() << "Result state = " << static_cast<std::uint16_t>(state);

    return ara::com::e2e::Result{state, checkStatus};
}

}  // namespace

namespace ara
{
namespace com
{
namespace e2exf
{

bool StatusHandler::Configure(const ara::core::String& bindingConfigurationPath,
    ConfigurationFormat bindingConfigurationFormat,
    const ara::core::String& e2exfConfigurationPath,
    ConfigurationFormat e2exfConfigurationFormat)
{
    return StatusHandlerImpl::instance().Configure(
        bindingConfigurationPath, bindingConfigurationFormat, e2exfConfigurationPath, e2exfConfigurationFormat);
}

ara::com::e2e::Result StatusHandler::HandleCheckStatus(std::uint16_t serviceId,
    std::uint16_t instanceId,
    std::uint16_t eventId,
    ara::com::e2e::ProfileCheckStatus checkStatus)
{
    return StatusHandlerImpl::instance().HandleCheckStatus(serviceId, instanceId, eventId, checkStatus);
}

}  // namespace e2exf
}  // namespace com
}  // namespace ara
