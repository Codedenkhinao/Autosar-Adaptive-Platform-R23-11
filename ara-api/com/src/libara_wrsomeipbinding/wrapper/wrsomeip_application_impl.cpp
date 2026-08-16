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

#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_application_wrapper.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_payload_wrapper.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_message_wrapper.h"
#include "ara/com/internal/wrsomeip/wrapper/wrsomeip_logger_wrapper.h"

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

STATUS WrsomeipApplication::offer_service(types::ServiceApplication* _service_app,
    types::ServiceId _sd_service,
    types::InstanceId _instance,
    types::major_version_t _major,
    types::minor_version_t _minor)
{
    STATUS ret = OK;
    if (_service_app) {
        ret = servAppOfferServ(_service_app, _sd_service, _instance, _major, _minor);
    } else {
        ret = ERROR;
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
    return ret;
}

STATUS WrsomeipApplication::stop_offer_service(types::ServiceApplication* _service_app,
    types::ServiceId _sd_service,
    types::InstanceId _instance,
    types::major_version_t _major,
    types::minor_version_t _minor)
{
    STATUS ret = OK;
    if (_service_app) {
        ret = servAppStopOfferServ(_service_app, _sd_service, _instance, _major, _minor);
    } else {
        ret = ERROR;
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
    return ret;
}

STATUS WrsomeipApplication::request_service(types::ServiceApplication* _service_app,
    types::ServiceId _service_id,
    types::InstanceId _instance,
    types::major_version_t _major,
    types::minor_version_t _minor)
{
    STATUS ret = OK;
    if (_service_app) {
        ret = servAppRequestServ(_service_app, _service_id, _instance, _major, _minor);
    } else {
        ret = ERROR;
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
    return ret;
}

STATUS WrsomeipApplication::release_service(types::ServiceApplication* _service_app,
    types::ServiceId _service_id,
    types::InstanceId _instance,
    types::major_version_t _major,
    types::minor_version_t _minor)
{
    STATUS ret = OK;
    if (_service_app) {
        ret = servAppReleaseServ(_service_app, _service_id, _instance, _major, _minor);
    } else {
        ret = ERROR;
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
    return ret;
}

void WrsomeipApplication::subscribe(types::ServiceApplication* service_app,
    types::ServiceId service_id,
    types::InstanceId instance,
    const types::EventGroup ev_group,
    types::major_version_t service_major_version,
    types::EventId event)
{
    if (service_app) {
        STATUS ret = servAppSubscribe(service_app, service_id, instance, ev_group, service_major_version, event);
        if (ret == ERROR) {
            logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] Event: " << event
                                     << " cannot subscribe to group: " << ev_group;
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::unsubscribe(types::ServiceApplication* service_app,
    types::ServiceId service_id,
    types::InstanceId instance,
    const types::EventGroup ev_group)
{
    if (service_app) {
        STATUS ret = servAppUnsubscribe(service_app, service_id, instance, ev_group);
        if (ret == ERROR) {
            logger::log().LogError() << "[BINDING][" << __FUNCTION__
                                     << "] Error unscubscribing event gorup: " << ev_group;
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

STATUS WrsomeipApplication::send(types::ServiceApplication* _service,
    types::ServiceId _service_id,
    types::InstanceId _instance_id,
    std::shared_ptr<WrsomeipMessage> _message)
{
    SOMEIP_MESSAGE* pMsgReq = someipCreateRequest(false);
    if (pMsgReq == NULL) {
        logger::log().LogDebug() << "[BINDING][" << __FUNCTION__ << "] failed to allocate request";
        return ERROR;
    }
    if (_message != NULL) {
        std::shared_ptr<WrsomeipPayload> pPayload;
        pPayload = _message->get_payload();
        pMsgReq->pPld = someipPayloadNew(pPayload->get_data(), pPayload->get_length());
        pMsgReq->pHdr->method = _message->get_method();
    } else {
        logger::log().LogDebug() << "[BINDING][" << __FUNCTION__ << "] message is null";
        int pld = 0;
        SOMEIP_PAYLOAD* pRspPayload = someipPayloadNew(reinterpret_cast<uint8_t*>(&pld), sizeof(pld));
        pMsgReq->pPld = pRspPayload;
    }

    STATUS ret;

    if (pMsgReq->pPld != NULL) {
        pMsgReq->pHdr->service = _service_id;
        pMsgReq->pHdr->instance = _instance_id;

        if (_service) {
            ret = servAppSend(_service, pMsgReq);
            if (ret == OK && _message != NULL) {
                _message->set_client(pMsgReq->pHdr->client);
                _message->set_session(pMsgReq->pHdr->session);
            }
        } else {
            ret = ERROR;
            logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
        }
        someipPayloadDelete(pMsgReq->pPld);
    } else {
        ret = ERROR;
        logger::log().LogDebug() << "[BINDING][" << __FUNCTION__ << "] failed to allocate payload";
    }
    someipMessageDelete(pMsgReq, 0);
    return ret;
}

STATUS WrsomeipApplication::send_response(types::ServiceApplication* serviceApp,
    std::shared_ptr<WrsomeipMessage> responseMsg)
{
    SOMEIP_MESSAGE* pMsgResp;
    STATUS ret = OK;
    if (!serviceApp || responseMsg == nullptr) {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] service app or response message is null";
        return ERROR;
    }
    types::ServiceId serviceID = responseMsg->get_service();
    types::InstanceId instanceID = responseMsg->get_instance();

    SOMEIP_MESSAGE* pMsgReq = someipCreateRequest(false);
    pMsgReq->pHdr->service = serviceID;
    pMsgReq->pHdr->instance = instanceID;
    pMsgReq->isLoc = responseMsg->is_reliable();
    pMsgReq->pHdr->method = responseMsg->get_method();
    pMsgReq->pHdr->client = responseMsg->get_client();
    pMsgReq->pHdr->session = responseMsg->get_session();

    pMsgResp = someipCreateResponse(pMsgReq);
    if (pMsgResp == NULL) {
        logger::log().LogDebug() << "[BINDING][" << __FUNCTION__ << "] Cannot create response";
        someipMessageDelete(pMsgReq, 0);
        return ERROR;
    }
    std::shared_ptr<WrsomeipPayload> pPayload;
    pPayload = responseMsg->get_payload();
    pMsgResp->pPld = someipPayloadNew(pPayload->get_data(), pPayload->get_length());
    if (serviceApp) {
        ret = servAppSend(serviceApp, pMsgResp);
        if (ret != OK) {
            logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] Cannot send response";
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__
                                 << "] Cannot send response. ervice application is null";
    }
    someipMessageDelete(pMsgReq, 0);
    someipMessageDelete(pMsgResp, 0);
    return ret;
}

STATUS WrsomeipApplication::notify(types::ServiceApplication* _service,
    types::ServiceId _sd_service,
    types::InstanceId _instance_id,
    types::EventId _event,
    SOMEIP_PAYLOAD* _payload)
{
    STATUS ret = OK;
    if (_service) {
        ret = servAppNotify(_service, _sd_service, _instance_id, _event, _payload);
    } else {
        ret = ERROR;
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
    return ret;
}

void WrsomeipApplication::register_message_handler(types::ServiceApplication* _service,
    types::ServiceId id_service,
    types::InstanceId _instance,
    types::MethodId _method,
    message_cbk_handler_t _handler)
{
    if (_service) {
        servAppRegMsgHnd(_service, id_service, _instance, _method, static_cast<SA_CBK_MSG>(_handler));
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::register_subscription_handler(types::ServiceApplication* _service,
    types::ServiceId id_service,
    types::InstanceId _instance,
    types::EventGroup ev_group,
    subscription_cbk_handler_t _handler)
{
    if (_service) {
        servAppRegSubHnd(_service, id_service, _instance, ev_group, static_cast<SA_CBK_SUB>(_handler));
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::unregister_subscription_handler(types::ServiceApplication* _service,
    types::ServiceId id_service,
    types::InstanceId _instance,
    types::EventGroup ev_group)
{
    if (_service) {
        servAppUnregSubHnd(_service, id_service, _instance, ev_group);
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::offer_event(types::ServiceApplication* _service_app,
    types::ServiceId _service,
    types::InstanceId _instance,
    types::EventId _event,
    const std::set<types::EventGroup>& _eventGroup,
    bool is_field)
{
    if (_service_app) {
        for (auto eg : _eventGroup) {
            STATUS ret = servAppOfferEvent(_service_app, _service, _instance, _event, eg, is_field);
            if (ret == ERROR) {
                logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] Cannot offer " << _event
                                         << " from event group: " << eg;
            }
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::stop_offer_event(types::ServiceApplication* _service_app,
    types::ServiceId _service_id,
    types::InstanceId _instance,
    types::event_t _event,
    const std::set<types::EventGroup>& _eventGroup)
{
    if (_service_app) {
        for (auto eg : _eventGroup) {
            STATUS ret = servAppStopOfferEvent(_service_app, _service_id, _instance, _event, eg);
            if (ret == ERROR) {
                logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] cannot stop offering " << _event
                                         << " from event group: " << eg;
            }
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::request_event(types::ServiceApplication* service_app,
    types::ServiceId service_id,
    types::instance_t instance_id,
    types::EventId event_id,
    const types::EventGroup ev_group,
    bool is_field)
{
    static_cast<void>(is_field);
    if (service_app) {
        STATUS ret = servAppRequestEvent(service_app, service_id, instance_id, event_id, ev_group, is_field);
        if (ret == ERROR) {
            logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] cannot request " << event_id
                                     << " from event group: " << ev_group;
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::release_event(types::ServiceApplication* service_app,
    types::ServiceId service_id,
    types::instance_t instance_id,
    types::EventId event_id,
    const types::EventGroup ev_group)
{
    if (service_app) {
        STATUS ret = servAppReleaseEvent(service_app, service_id, instance_id, event_id, ev_group);
        if (ret == ERROR) {
            logger::log().LogError() << "[BINDING][" << __FUNCTION__ << "] cannot release " << event_id
                                     << " from event group: " << ev_group;
        }
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " service app is null";
    }
}

void WrsomeipApplication::unregister_message_handler(types::ServiceApplication* service_app,
    types::ServiceId id_service,
    types::InstanceId instance,
    types::MethodId method)
{
    if (service_app) {
        servAppUnregMsgHnd(service_app, id_service, instance, method);
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__ << " cannot unregister method: " << method;
    }
}

void WrsomeipApplication::unregister_avail_handler(types::ServiceApplication* service_app,
    types::ServiceId id_service,
    types::InstanceId instance)
{
    if (service_app) {
        servAppUnregAvailHnd(service_app, id_service, instance);
    } else {
        logger::log().LogError() << "[BINDING][" << __FUNCTION__
                                 << " cannot unregister availability handler for service: " << id_service;
    }
}

}  // namespace wrapper
}  // namespace wrsomeip
}  // namespace internal
}  // namespace com
}  // namespace ara
