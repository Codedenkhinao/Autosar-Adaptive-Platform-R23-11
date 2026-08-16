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

#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_message_wrapper.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_runtime_wrapper.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_payload_wrapper.h"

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

// when this object is constructed we create an empty someip header and message
WrsomeipMessage::WrsomeipMessage()
    : payload_(WrsomeipRuntime::get()->create_payload())
{
    header_ = someipHeaderNew();
    message_ = someipMessageNew();
}

WrsomeipMessage::~WrsomeipMessage()
{ }

types::SomeIPMessage* WrsomeipMessage::cast_to_someip_message(std::shared_ptr<wrapper::WrsomeipMessage> _message)
{
    // SOMEIP_MESSAGE* message_ = _message->message_;
    SOMEIP_PAYLOAD* pRspPayload;
    int pld = 0;

    pRspPayload = someipPayloadNew(reinterpret_cast<uint8_t*>(&pld), sizeof(pld));
    _message->message_ = someipMessageNew();
    someipMessageInit(message_);
    _message->message_->pPld = pRspPayload;
    _message->message_->pHdr->service = ANY_SERV_ID;
    _message->message_->pHdr->instance = ANY_INST_ID;

    return _message->message_;
}

/*
Someip message getter / setter implementation
*/
void WrsomeipMessage::set_message_data(message_t* message_data)
{
    message_data_ = message_data;
}

message_t* WrsomeipMessage::get_message_data()
{
    return message_data_;
}

void WrsomeipMessage::set_message_size(message_size_t message_size)
{
    message_size_ = message_size;
}

message_size_t WrsomeipMessage::get_message_size()
{
    return message_size_;
}

void WrsomeipMessage::set_message_length(length_t message_length)
{
    message_length_ = message_length;
}

length_t WrsomeipMessage::get_message_length()
{
    return message_length_;
}

void WrsomeipMessage::set_message_serializer(message_serial_t* serializer)
{
    serializer_ = serializer;
}

message_serial_t* WrsomeipMessage::get_message_serializer()
{
    return serializer_;
}

/*
Someip header getter/setter implementation
*/

void WrsomeipMessage::set_header(SomeIpHeader header)
{
    header_ = header;
}

SomeIpHeader WrsomeipMessage::get_header()
{
    return header_;
}

// Returns a pointer to the message payload.
std::shared_ptr<WrsomeipPayload> WrsomeipMessage::get_payload()
{
    return payload_;
}

void WrsomeipMessage::set_payload(std::shared_ptr<WrsomeipPayload> _payload)
{
    payload_ = _payload;
}

ServiceId WrsomeipMessage::get_service() const
{
    return header_->service;
}

void WrsomeipMessage::set_service(ServiceId _service)
{
    header_->service = _service;
}

InstanceId WrsomeipMessage::get_instance()
{
    return header_->instance;
}

void WrsomeipMessage::set_instance(InstanceId _instance)
{
    header_->instance = _instance;
}

method_t WrsomeipMessage::get_method() const
{
    return header_->method;
}

void WrsomeipMessage::set_method(method_t _method)
{
    header_->method = _method;
}

length_t WrsomeipMessage::get_length() const
{
    return header_->length;
}

request_t WrsomeipMessage::get_request() const
{
    return CONVERT_WORD_TO_LONG(header_->client, header_->session);
}

interface_version_t WrsomeipMessage::get_interface_version()
{
    return header_->ifaceVer;
}

void WrsomeipMessage::set_interface_version(interface_version_t _version)
{
    header_->ifaceVer = _version;
}

void WrsomeipMessage::set_protocol_version(protocol_version_t _version)
{
    header_->protVer = _version;
}

void WrsomeipMessage::set_message_type(message_type_e _type)
{
    header_->msgType = _type;
}

void WrsomeipMessage::set_reliable(bool _is_reliable)
{
    is_reliable_ = _is_reliable;
}

bool WrsomeipMessage::is_reliable()
{
    return is_reliable_;
}

return_code_t WrsomeipMessage::get_return_code()
{
    return header_->retCode;
}

void WrsomeipMessage::set_return_code(return_code_e _code)
{
    header_->retCode = _code;
}

client_t WrsomeipMessage::get_client()
{
    return header_->client;
}

void WrsomeipMessage::set_client(client_t _client)
{
    header_->client = _client;
}

session_t WrsomeipMessage::get_session()
{
    return header_->session;
}

void WrsomeipMessage::set_session(session_t _session)
{
    header_->session = _session;
}

}  // namespace wrapper
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
