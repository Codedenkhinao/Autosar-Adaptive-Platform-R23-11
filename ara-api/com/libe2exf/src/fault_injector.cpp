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

#include <ctime>
#include <iostream>

#include "fault_injector.h"

namespace ara
{

namespace com
{

namespace e2exf
{

FaultInjector::FaultMethod FaultInjector::pass
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>& history) {
          (void)inputBuffer;
          (void)history;
          return true;
      };
FaultInjector::FaultMethod FaultInjector::lost
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>& history) {
          (void)inputBuffer;
          (void)history;
          return false;
      };

FaultInjector::FaultMethod FaultInjector::repeat
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>& history) {
          inputBuffer = history.back();
          return true;
      };
FaultInjector::FaultMethod FaultInjector::singleBitCorruption
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>&) {
          std::srand(std::time(nullptr));
          uint8_t corruptedByteMask = 1U << (std::rand() % 8U);
          uint32_t corruptedBytePosition = std::rand() % inputBuffer.size();
          inputBuffer[corruptedBytePosition] ^= corruptedByteMask;
          return true;
      };
FaultInjector::FaultMethod FaultInjector::singleBitCorruptionInE2EHeader
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>&) {
          std::srand(std::time(nullptr));
          uint8_t corruptedByteMask = 1U << (std::rand() % 8U);
          uint32_t corruptedBytePosition = std::rand() % 12U;
          inputBuffer[16U + corruptedBytePosition] ^= corruptedByteMask;
          return true;
      };
FaultInjector::FaultMethod FaultInjector::partialDelivery
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>&) {
          // trim last byte
          inputBuffer.resize(inputBuffer.size() - 1U);
          return true;
      };
FaultInjector::FaultMethod FaultInjector::swapBytes
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>&) {
          std::srand(std::time(nullptr));
          uint32_t firstBytePosition = std::rand() % inputBuffer.size();
          uint32_t secondBytePosition = std::rand() % inputBuffer.size();
          while ((firstBytePosition == secondBytePosition)
              || (inputBuffer[firstBytePosition] == inputBuffer[secondBytePosition])) {
              secondBytePosition = std::rand() % inputBuffer.size();
          }
          std::swap(inputBuffer[firstBytePosition], inputBuffer[secondBytePosition]);
          return true;
      };
FaultInjector::FaultMethod FaultInjector::repeatTwoStepsBefore
    = [](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>& history) {
          inputBuffer = history[history.size() - 2U];
          return true;
      };
FaultInjector::FaultMethod FaultInjector::Resend(uint32_t historyQueueOffset)
{
    return [historyQueueOffset](apd::crc::Buffer& inputBuffer, ara::core::Vector<apd::crc::Buffer>& history) {
        // trim last byte
        inputBuffer = history[history.size() - historyQueueOffset];
        return true;
    };
}

ara::core::Vector<apd::crc::Buffer> FaultInjector::history_;
std::queue<FaultInjector::FaultMethodWithLog> FaultInjector::faultMethodQueue;

void FaultInjector::RegisterMethod(FaultInjector::FaultMethodWithLog methodWithLog)
{
    faultMethodQueue.push(methodWithLog);
}
bool FaultInjector::Corrupt(apd::crc::Buffer& inputBuffer)
{
    bool ret = true;
    if (!faultMethodQueue.empty()) {
        FaultMethodWithLog faultMethodWithLog = faultMethodQueue.front();
        ret = faultMethodWithLog.first(inputBuffer, history_);
        if (faultMethodWithLog.second != "") {
            std::cout << faultMethodWithLog.second << std::endl;
        }
        history_.push_back(inputBuffer);
        faultMethodQueue.pop();
    }
    return ret;
}
}  // namespace e2exf
}  // namespace com
}  // namespace ara
