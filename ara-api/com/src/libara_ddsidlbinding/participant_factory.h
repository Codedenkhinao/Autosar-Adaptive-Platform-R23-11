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

#ifndef ARA_COM_SRC_LIBARA_DDSIDLBINDING_PARTICIPANT_FACTORY_H_
#define ARA_COM_SRC_LIBARA_DDSIDLBINDING_PARTICIPANT_FACTORY_H_

#include <memory>

#include <dds/DCPS/Service_Participant.h>

#include "ara/com/internal/dds_idl/types.h"
#include "ara/core/string.h"

namespace ara
{
namespace com
{
namespace internal
{
namespace dds
{

class ParticipantFactory
{
public:
    ParticipantFactory(ParticipantFactory&&) = delete;
    ParticipantFactory(ParticipantFactory const&) = delete;

    ParticipantFactory& operator=(ParticipantFactory&&) = delete;
    ParticipantFactory& operator=(ParticipantFactory const&) = delete;

    ~ParticipantFactory();

    static std::shared_ptr<ParticipantFactory> get();

    /// @brief Create new DDS domainParticipant object
    ///
    /// @uptrace{SWS_CM_11002, 71ae4cddb0b06a5aecb2c015d7b67a034978f6cf}
    ::DDS::DomainParticipant_ptr createParticipant(types::DomainId domainId, ara::core::StringView qosProfile);
    void deleteParticipant(::DDS::DomainParticipant_ptr participant);

private:
    ::DDS::DomainParticipantFactory_var factory_;

    ParticipantFactory();
};

}  // namespace dds
}  // namespace internal
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_SRC_LIBARA_DDSIDLBINDING_PARTICIPANT_FACTORY_H_
