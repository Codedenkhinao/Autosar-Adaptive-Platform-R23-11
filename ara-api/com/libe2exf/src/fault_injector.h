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

#ifndef ARA_COM_LIBE2EXF_FAULT_INJECTOR_H
#define ARA_COM_LIBE2EXF_FAULT_INJECTOR_H

#include <apd/crc/buffer.h>
#include <functional>
#include <queue>
#include "ara/core/vector.h"
#include "ara/core/string.h"

namespace ara
{

namespace com
{

namespace e2exf
{

class FaultInjector
{
public:
    using FaultMethod = std::function<bool(apd::crc::Buffer& buffer, ara::core::Vector<apd::crc::Buffer>& history)>;
    using FaultMethodWithLog = std::pair<FaultMethod, ara::core::String>;
    static FaultMethod pass;
    static FaultMethod lost;
    static FaultMethod repeat;
    static FaultMethod singleBitCorruption;
    static FaultMethod singleBitCorruptionInE2EHeader;
    static FaultMethod partialDelivery;
    static FaultMethod swapBytes;
    static FaultMethod repeatTwoStepsBefore;
    static FaultMethod Resend(uint32_t historyQueueOffset);

    static ara::core::Vector<apd::crc::Buffer> history_;

    static void RegisterMethod(FaultMethodWithLog methodWithLog);
    static bool Corrupt(apd::crc::Buffer& inputBuffer);

    static std::queue<FaultMethodWithLog> faultMethodQueue;
};

}  // namespace e2exf
}  // namespace com
}  // namespace ara

#endif  // ARA_COM_LIBE2EXF_FAULT_INJECTOR_H
