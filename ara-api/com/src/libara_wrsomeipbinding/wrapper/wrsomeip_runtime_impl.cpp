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

#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_runtime_wrapper.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace wrsomeip
{
namespace wrapper
{

std::shared_ptr<WrsomeipRuntime> WrsomeipRuntime::the_runtime_ = std::make_shared<WrsomeipRuntime>();
uint32_t postfix_id = 0;

std::shared_ptr<WrsomeipRuntime> WrsomeipRuntime::get()
{
    return the_runtime_;
}

std::shared_ptr<WrsomeipApplication> WrsomeipRuntime::create_application(const std::string& _name)
{
    std::lock_guard<std::mutex> its_lock(applications_mutex_);
    std::string its_name_ = _name;
    auto found_application = applications_.find(_name);
    if (found_application != applications_.end()) {
        its_name_ += "_" + std::to_string(postfix_id++);
    }
    std::shared_ptr<WrsomeipApplication> application = std::make_shared<WrsomeipApplication>(its_name_);
    applications_[its_name_] = application;
    return application;
}

std::shared_ptr<WrsomeipMessage> WrsomeipRuntime::create_request(bool _reliable) const
{
    std::shared_ptr<WrsomeipMessage> its_request = std::make_shared<WrsomeipMessage>();

    its_request->set_protocol_version(SOMEIP_PROTOCOL_VERSION);
    its_request->set_message_type(E_REQUEST);
    its_request->set_return_code(E_OK);
    its_request->set_reliable(_reliable);
    its_request->set_interface_version(DEFAULT_MAJOR);
    return (its_request);
}

std::shared_ptr<WrsomeipMessage> WrsomeipRuntime::create_response(
    const std::shared_ptr<WrsomeipMessage>& _request) const
{
    std::shared_ptr<WrsomeipMessage> its_response = std::make_shared<WrsomeipMessage>();

    its_response->set_service(_request->get_service());
    its_response->set_instance(_request->get_instance());
    its_response->set_method(_request->get_method());
    its_response->set_client(_request->get_client());
    its_response->set_session(_request->get_session());
    its_response->set_interface_version(_request->get_interface_version());
    its_response->set_message_type(E_RESPONSE);
    its_response->set_return_code(E_OK);
    its_response->set_reliable(_request->is_reliable());

    return (its_response);
}

std::shared_ptr<WrsomeipPayload> WrsomeipRuntime::create_payload() const
{
    return (std::make_shared<WrsomeipPayload>());
}

std::shared_ptr<WrsomeipPayload> WrsomeipRuntime::create_payload(const byte_t* _data, uint32_t _size) const
{
    return (std::make_shared<WrsomeipPayload>(_data, _size));
}

std::shared_ptr<WrsomeipPayload> WrsomeipRuntime::create_payload(const std::vector<byte_t>& _data) const
{
    return (std::make_shared<WrsomeipPayload>(_data));
}

}  // namespace wrapper
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
