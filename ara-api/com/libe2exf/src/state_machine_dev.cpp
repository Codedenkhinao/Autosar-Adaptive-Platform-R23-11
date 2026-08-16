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

#include "state_machine_dev.h"

namespace ara
{

namespace com
{

namespace e2exf
{

std::ostream& operator<<(std::ostream& os, const ara::com::e2e::ProfileCheckStatus& genericProfileCheckStatus)
{
    switch (genericProfileCheckStatus) {
    case ara::com::e2e::ProfileCheckStatus::kOk:
        os << "OK";
        break;
    case ara::com::e2e::ProfileCheckStatus::kRepeated:
        os << "Repeated";
        break;
    case ara::com::e2e::ProfileCheckStatus::kWrongSequence:
        os << "WrongSequence";
        break;
    case ara::com::e2e::ProfileCheckStatus::kError:
        os << "Error";
        break;
    case ara::com::e2e::ProfileCheckStatus::kNotAvailable:
        os << "NOT_AVAILABLE";
        break;
    case ara::com::e2e::ProfileCheckStatus::kNoNewData:
        os << "NoNewData";
        break;
    default:
        os << "==UNKNOWN==";
        break;
    }
    return os;
}

std::ostream& operator<<(std::ostream& os, const ara::com::e2e::SMState& smState)
{
    switch (smState) {
    case ara::com::e2e::SMState::kInit:
        os << "INIT";
        break;
    case ara::com::e2e::SMState::kInvalid:
        os << "INVALID";
        break;
    case ara::com::e2e::SMState::kNoData:
        os << "NODATA";
        break;
    case ara::com::e2e::SMState::kValid:
        os << "VALID";
        break;
    default:
        os << "==UNKNOWN==";
        break;
    }
    return os;
}

}  // namespace e2exf
}  // namespace com
}  // namespace ara
