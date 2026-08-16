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

/// @uptrace{SWS_CM_01013, b95dc3dd43faa8ae75178139bc4f27b323bcd43b}
/// @file types.h

/// @uptrace{SWS_CM_01019, 6159e9577cc8cf5d9f73c98ea9a4e6ca267f9bab}
/// The ARA::COM API uses certain specific types in its standardized proxy-/skeleton and runtime interfaces. The idea
/// here is that the API only expects a certain behaviour/interfaces of those types. ARA:COM does NOT fully
/// define/implement those types.

/// @brief General types used in ARA::COM API.

#ifndef ARA_COM_TYPES_H
#define ARA_COM_TYPES_H

#include <functional>
#include <memory>
#include "ara/core/vector.h"

#include "sample_ptr.h"
#include "internal/proxy/event_data_container.h"
#include "ara/com/instance_identifier.h"

/// @uptrace{SWS_CM_01018, d258a2ced11898fd847ee7499158b2eaae199827}
namespace ara
{
namespace com
{

/// @defgroup commontypes Common types
///
/// @brief Defines common types used throughout ara::com.
///
/// These types are either strictly defined by the specification or they are at least constrained since the're exposed
/// to the application developer and thus are part of the API.

// Forward declaration of ara::com::internal::proxy::ProxyFactory so that we can
// declare the callback function below.
namespace internal
{
namespace proxy
{

class ProxyFactory;
}
}  // namespace internal

/// @brief Method call processing modes for the service implementation side (skeleton).
///
/// @uptrace{SWS_CM_00301, 90cb71ae7c93b26f81367274fc4efb4dc7527cc6}
enum class MethodCallProcessingMode : std::uint8_t
{
    kPoll,
    kEvent,
    kEventSingleThread
};

/// @brief Identifier for a triggered FindService request.
///
/// This identifier is needed to later cancel the FindService request.
/// TODO: check comparibility & copyability according to spec.
/// @uptrace{SWS_CM_00303, 3c1d41b8866f2b5ddeabcfca59cf8cf3477e4186}
struct FindServiceHandle
{
    FindServiceHandle()
        : instance_id{InstanceIdentifier::MakeAny()}
    { }

    FindServiceHandle(internal::ServiceId srvc_id, ara::com::InstanceIdentifier instnc_id, std::uint32_t id)
        : service_id{srvc_id}
        , instance_id{instnc_id}
        , uid{id}
    { }

    internal::ServiceId service_id;
    ara::com::InstanceIdentifier instance_id;
    std::uint32_t uid;
};

/// @brief Container for a list of service handles.
///
/// @see ara::com::FindService
///
/// @uptrace{SWS_CM_00304, b62d93c70a03281877676340cbd007cc4c0b45c9}
template <typename Handle>
using ServiceHandleContainer = ara::core::Vector<Handle>;

/// @brief Definition of the subscription state of an Event.
///
/// @uptrace{SWS_CM_00310, 904d763ca24c9e5f35354439556bc4c0c478fda2}
enum class SubscriptionState : std::uint8_t
{
    kSubscribed,
    kNotSubscribed,
    kSubscriptionPending
};

/// @brief Receive handler method, which is semantically a void(void) function.
///
/// @uptrace{SWS_CM_00309, 5bcd5314045a438bc296361250fea346338d993b}
using EventReceiveHandler = std::function<void()>;

/// @brief Definition of the subscription state of an Event.
///
/// @uptrace{SWS_CM_00311, 7f300d80189a9851e4774d72c7381216fe61b250}
using SubscriptionStateChangeHandler = std::function<void(ara::com::SubscriptionState)>;

/// @brief Pointer to allocated sample on service side.
///
/// @uptrace{SWS_CM_00308, a41100a9bf23cad2238a2fb8ace412a8753cdb02}
template <typename T>
using SampleAllocateePtr = std::unique_ptr<T>;

/// @brief Handler that gets called in case service availability for services which have been searched for via
/// FindService() has changed.
///
/// @uptrace{SWS_CM_00383, f4f2e7939bc0f1c64dfe70f10e5fda3f9f2e6469}
template <typename T>
using FindServiceHandler = std::function<void(ServiceHandleContainer<T>, FindServiceHandle)>;

/// @brief Callback from a binding's proxy factory to the general proxy factory.
///
/// This callback differs from the @see FindServiceHandler callback in that it has type erasure applied. As can be seen,
/// the callback only names the base class instead of the concrete HandleType and thus is not a template.
using ProxyFactoryCallback
    = std::function<void(ServiceHandleContainer<std::shared_ptr<ara::com::internal::proxy::ProxyFactory>>,
        FindServiceHandle)>;

/// @brief The ServiceState enum used as return value from GetServiceState().
/// @uptrace{SWS_CM_01071, beb9dca44855cfeee606225695154834d030f6df}
enum ServiceState : std::uint8_t
{
    kNotAvailable,
    kAvailable
};

/// @brief The ServiceStateHandler function pointer used as input arguments for SetServiceStateChangeHandler().
/// @uptrace{SWS_CM_01072, c324c5d076b79e8478f2759abd040fabca5db69e}
using ServiceStateHandler = std::function<void(ara::com::ServiceState)>;

}  // namespace com
}  // namespace ara

#endif  // ARA_COM_TYPES_H
