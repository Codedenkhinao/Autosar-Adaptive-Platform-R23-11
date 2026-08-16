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

/**
 * @file
 */

#include "ara/exec/internal/execution_manager.h"
#include "boost/interprocess/ipc/message_queue.hpp"
#include "gtest/gtest.h"
#include "gmock/gmock.h"

using namespace boost::interprocess;
using namespace ara::core;
using testing::IsEmpty;
using testing::Not;
using testing::Contains;

namespace
{

int gArgc;
char** gArgv;

constexpr int kMaxMessageCount = 50;
constexpr size_t kMaxMessageSize = 100;

bool createMessageQueue(const String& queueName)
{
    message_queue::remove(queueName.c_str());

    try {
        message_queue mq(create_only, queueName.c_str(), kMaxMessageCount, kMaxMessageSize);
        return true;
    } catch (const interprocess_exception& ex) {
        message_queue::remove(queueName.c_str());
    }
    return false;
}

Vector<String> readMessageQueue(const String& queueName)
{
    Vector<String> messages;
    try {
        message_queue mq(open_or_create, queueName.c_str(), kMaxMessageCount, sizeof(char[kMaxMessageSize]));
        unsigned int priority;
        message_queue::size_type recvd_size;
        bool messageInQueue;

        do {
            ara::core::String s;
            s.resize(kMaxMessageSize);
            messageInQueue = mq.try_receive(&s[0], s.size(), recvd_size, priority);
            if (messageInQueue) {
                s.resize(recvd_size);
                messages.emplace_back(s);
            }
        } while (messageInQueue);

    } catch (const interprocess_exception& ex) {
        // message queue has to be removed anyway
    }
    message_queue::remove(queueName.c_str());
    return messages;
}

}  // namespace

TEST(ExecDependencyTest, SimpleOrder)
{
    ASSERT_LE(2, gArgc) << "The test needs the executable path and the ara root path as an argument.";
    String araRoot = gArgv[1];

    const String queueName = "executionDependencyTest";
    EXPECT_TRUE(createMessageQueue(queueName));

    ara::exec::internal::ExecutionManager::Run(araRoot.c_str());

    // read messages from mocked system calls after EM termination
    Vector<String> messages = readMessageQueue(queueName);
    EXPECT_THAT(messages, Not(IsEmpty()));

    // Check branch "test-process-a -> test-process-b -> test-process-c"

    const Vector<String> kExpectedOrderingForAbc = {"test-process-a started",
        "test-process-b started",
        "test-process-c started",
        "test-process-c terminated",
        "test-process-b terminated",
        "test-process-a terminated"};

    // Check branch "test-process-a -> test-process-d -> test-process-e -> test-process-f"

    const Vector<String> kExpectedOrderingForAdef = {"test-process-a started",
        "test-process-d started",
        "test-process-e started",
        "test-process-e terminated",
        "test-process-f started",
        "test-process-f terminated",
        "test-process-d terminated",
        "test-process-a terminated"};

    for (const auto& element : kExpectedOrderingForAbc) {
        EXPECT_THAT(messages, Contains(element));
    }

    for (std::size_t i = 1; i < kExpectedOrderingForAbc.size(); ++i) {
        ptrdiff_t pos = find(messages.begin(), messages.end(), kExpectedOrderingForAbc[i - 1]) - messages.begin();
        ptrdiff_t pos2 = find(messages.begin(), messages.end(), kExpectedOrderingForAbc[i]) - messages.begin();
        EXPECT_GT(pos2, pos);
    }

    for (const auto& element : kExpectedOrderingForAdef) {
        EXPECT_THAT(messages, Contains(element));
    }

    for (std::size_t i = 1; i < kExpectedOrderingForAdef.size(); ++i) {
        ptrdiff_t pos = find(messages.begin(), messages.end(), kExpectedOrderingForAdef[i - 1]) - messages.begin();
        ptrdiff_t pos2 = find(messages.begin(), messages.end(), kExpectedOrderingForAdef[i]) - messages.begin();
        EXPECT_GT(pos2, pos);
    }
}

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);

    // Note: this should be done after the call for ::testing::InitGoogleTest()
    gArgc = argc;
    gArgv = argv;

    return RUN_ALL_TESTS();
}
