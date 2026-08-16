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

#include "dcm/conversation/conversation.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <utility>

#include "common/work_unit.h"
#include "dcm/connection/connection.h"
#include "uds/session_type.h"
using ara::diag::uds::SessionType;
#include "uds/uds_error_code.h"
using ara::diag::uds::UdsNegativeResponseCode;
#include "uds/uds_services.h"
using ara::diag::uds::UdsServices;
#include "uds_transport/uds_message_ext.h"
using ara::diag::uds_transport::UdsMessageExt;
#include "dcm/conversation/conversation_manager.h"
#include "dcm/service/i_service_validation.h"
#include "dcm/service/service_dispatch_table.h"
#include "dcm/service/work_unit_service.h"
#include "dcm/service/registry/registry_collection.h"
using ara::diag::dcm::service::Registry;
#include "dcm/service/registry/session_registry.h"
using ara::diag::dcm::service::SessionRegistry;

using namespace ara::log;

namespace ara
{
namespace diag
{
namespace dcm
{
namespace conversation
{

const common::Timer::Clock::duration Conversation::kS3_server_{std::chrono::seconds(5)};

Conversation::Conversation(const std::weak_ptr<ConversationManager> conversation_manager,
    connection::ConnectionPtr connection,
    const uint16_t uds_sa,
    const uint16_t uds_ta,
    const ConversationId conversation_id)
    : conversation_manager_(conversation_manager)
    , connection_(connection)
    , p2_timer_([this](const boost::any& user_data) { HandleP2Timer(user_data); })
    , uds_sa_(uds_sa)
    , uds_ta_(uds_ta)
    , conversation_id_(conversation_id)
    , log_(ara::log::CreateLogger("CONV", "Conversation context"))
    , s3_timer_([this](const boost::any&) { ChangeSession(SessionType::kDefault); })
    , m_subscriberId(Registry::Instance().sessions.Subscribe(
          [this](const SessionRegistry::ClientAddress addr, const ara::core::Optional<const SessionType> newSession) {
              if (addr != GetSa() && newSession && *newSession != SessionType::kDefault
                  && GetCurrentSession() == SessionType::kDefault)
                  // other conversation is now in elevated session
                  Cancel();
          }))
{ }

Conversation::~Conversation()
{
    if (m_subscriberId) {
        Registry::Instance().sessions.Unsubscribe(*m_subscriberId);
    }
    Registry::Instance().sessions.DeleteSession(GetSa());
}

void Conversation::HandleMessage(const UdsMessageExt& message)
{
    log_.LogVerbose() << "Conversation::HandleMessage: Received message (SID (decimal) "
                      << int(message.GetRequestSid().value_or(0)) << "): " << message << " - ";
    std::lock_guard<std::recursive_mutex> lock{conversation_mutex_};
    if (IsBusy() || OtherElevatedSessionPresent()) {
        log_.LogVerbose() << "BusyRepeatRequest";
        // Server currently busy. Respond with 'busyRepeatRequest'
        const auto& busy_message = message.CreateNack(UdsNegativeResponseCode::kBusyRepeatRequest);
        connection_->Transmit(busy_message);
        return;
    }

    log_.LogVerbose() << "Enqueued";
    const auto sid = static_cast<UdsServices>(message.GetRequestSid().value_or(0));
    auto processor = GetConversationManager()->GetServiceDispatchTable().GetServiceProcessor(sid);
    auto work_unit = std::make_shared<service::WorkUnitService>(
        processor, shared_from_this(), std::move(message), GetConversationManager()->GetNextRequestHandle());
    current_work_unit_ = work_unit;
    if (processor->IsResponsePendingActive()) {
        p2_timer_.StartPeriodicDelayed(GetP2TimingForSession().p2, fence_id_.load());
    }
    GetConversationManager()->GetThreadPool().SubmitWork(work_unit);
    GetConversationManager()->GetDiagnosticStatusInterface().Notify();
}

void Conversation::Transmit(const bool send_message, const UdsMessageExt& message, const uint16_t request_handle)
{
    std::lock_guard<std::recursive_mutex> lock{conversation_mutex_};
    if (is_canceled_) {
        ProcessingDone();
    } else if (IsBusy()) {
        bool send_confirmed = true;
        if (send_message) {
            log_.LogInfo() << "Conversation::Transmit: Transmitting response.";
            send_confirmed = connection_->Transmit(message);
        }
        auto confirmation_status = service::ServiceValidation::ConfirmationStatusType::positiveResponseOK;
        if (message.IsNegativeResponseMessage() == true) {
            if (send_confirmed == true) {
                confirmation_status = service::ServiceValidation::ConfirmationStatusType::negativeResponseOK;
            } else {
                confirmation_status = service::ServiceValidation::ConfirmationStatusType::negativeResponseNotOK;
            }
        } else if (send_confirmed == false) {
            confirmation_status = service::ServiceValidation::ConfirmationStatusType::positiveResponseNotOK;
        }
        auto& confirmation_dispatch_vector = GetConversationManager()->GetServiceValidationVector();

        for (auto& iterator : confirmation_dispatch_vector) {
            iterator->Confirmation(GetCurrentSession(), confirmation_status, request_handle);
        }
        ProcessingDone();
    } else {
        throw std::runtime_error("Conversation::Transmit called while no request was pending.");
    }
}

void Conversation::HandleP2Timer(const boost::any& user_data)
{
    std::lock_guard<std::recursive_mutex> lock{conversation_mutex_};
    if (boost::any_cast<unsigned>(user_data) == fence_id_.load()) {
        const auto& work_unit = GetCurrentWorkUnit();
        if (work_unit) {
            const auto& response_pending = work_unit->GetMessage().CreateResponsePending();
            connection_->Transmit(response_pending);
        } else {
            throw std::runtime_error("Conversation::HandleP2Timer called while no request was pending.");
        }
    } else {
        // intentionally empty - nothing to do, callback arrived too late, simply ignore it.
    }
}

const Conversation::P2Timings& Conversation::GetP2TimingForSession() const
{
    const auto& timeout_map = GetConversationManager()->GetSessionP2TimeoutMap();
    const auto& it = timeout_map.find(current_session_);
    if (timeout_map.end() == it) {
        throw std::range_error("GetP2TimingForSession(): No P2 timing information for current session.");
    }
    return it->second;
}

void Conversation::ProcessingDone()
{
    log_.LogInfo() << "Conversation::ProcessingDone.";
    fence_id_++;
    StopP2Timer();
    is_canceled_ = false;
    current_work_unit_.reset();
    GetConversationManager()->GetDiagnosticStatusInterface().Notify();
}

service::WorkUnitService::Ptr Conversation::GetCurrentWorkUnit() const
{
    return current_work_unit_.lock();
}

bool Conversation::IsActive() const
{
    // Check if conversation is busy and not canceled, or conversation is in non-default session.
    return (IsBusy() && !is_canceled_) || GetCurrentSession() != SessionType::kDefault;
}

bool Conversation::IsBusy() const
{
    // Check if there is an actual object behind the shared pointer
    return static_cast<bool>(GetCurrentWorkUnit());
}

bool Conversation::ChangeSession(const SessionType new_session)
{
    std::lock_guard<std::recursive_mutex> lock(session_mutex_);

    if (IsSessionSupported(new_session) && IsSessionSupported(current_session_)) {
        if (SessionType::kDefault == new_session) {
            s3_timer_.Stop();
            // Switching to the default session is always okay.
            Registry::Instance().sessions.SetSession(GetSa(), new_session);
            current_session_ = new_session;
            return true;
        }

        if (!s3_timer_.IsRunning())
            s3_timer_.StartOnce(kS3_server_);
        if (Registry::Instance().sessions.TryToElevateSession(GetSa(), new_session)) {
            current_session_ = new_session;
            return true;
        }
    } else if (!IsSessionSupported(new_session)) {
        throw std::runtime_error{"Attempting to switch to a corrupted diagnostic session."};
    } else if (!IsSessionSupported(current_session_)) {
        // This should never happen. We always should be in a known session state
        throw std::runtime_error{"Current diagnostic session is corrupted"};
    }

    return false;
}

bool Conversation::OtherElevatedSessionPresent() const
{
    if (current_session_ != SessionType::kDefault) {
        // it would mean that this session is the one holding the elevated session so return false
        return false;
    }
    // if at least one (other) session is elevated => return true
    // the case that it's our own elevated session has been handled above
    return Registry::Instance().sessions.NumberOfElevatedSessions() != 0;
}

bool Conversation::IsSessionSupported(const SessionType session)
{
    switch (session) {
    // this are all supported sessions
    case SessionType::kDefault:
    case SessionType::kProgramming:
    case SessionType::kExtendedDiagnostic:
    case SessionType::kSafetySystemDiagnostic:
        return true;
    default:
        // not supported session
        return false;
    }
}

void Conversation::ResetS3Timer()
{
    if (s3_timer_.IsRunning()) {
        s3_timer_.StartOnce(kS3_server_);
    }
}

void Conversation::Cancel()
{
    StopP2Timer();
    std::lock_guard<std::recursive_mutex> lock{conversation_mutex_};
    if (IsBusy()) {
        is_canceled_ = true;
    }
    GetConversationManager()->GetDiagnosticStatusInterface().Notify();
}

std::ostream& operator<<(std::ostream& stream, const Conversation& conversation)
{
    // set format
    std::ios_base::fmtflags old_flags{stream.flags()};
    stream << std::setfill('0') << std::hex;
    stream << "SA: 0x" << std::setw(4) << conversation.GetSa();
    stream << ", TA: 0x" << std::setw(4) << conversation.GetTa();
    stream << std::dec << ", Id: " << int(conversation.GetId());

    // restore old format for stream
    stream.flags(old_flags);
    return stream;
}

LogStream& operator<<(LogStream& stream, const Conversation& conversation)
{
    // set format
    stream << "SA: 0x" << HexFormat(conversation.GetSa());
    stream << ", TA: 0x" << HexFormat(conversation.GetTa());
    stream << ", Id: " << int(conversation.GetId());

    return stream;
}

} /* namespace conversation */
} /* namespace dcm */
} /* namespace diag */
} /* namespace ara */
