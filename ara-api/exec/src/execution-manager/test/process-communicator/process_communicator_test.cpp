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

#include "gtest/gtest.h"
#include "gmock/gmock.h"

#include "ara/exec/internal/process_communicator.h"
#include "ara/exec/internal/modelled_process.h"
#include "posix_interface_mock.h"
#include "process_mock.h"

namespace test
{
using namespace ara::exec::internal;
using ::testing::Eq;

class ProcessCommunicatorTest : public ::testing::Test
{
protected:
    std::shared_ptr<POSIXInterfaceMock> posixInterface_ = std::make_shared<testing::NiceMock<POSIXInterfaceMock>>();
    std::shared_ptr<ProcessMock> process1 = std::make_shared<testing::NiceMock<ProcessMock>>();
    std::set<std::shared_ptr<ara::exec::internal::Process>> executedProcesses_{};
    ara::core::Vector<int> listOfSystemComponentPids_{};
    ProcessCommunicator processCommunicator_{executedProcesses_, listOfSystemComponentPids_, posixInterface_};
};

// Tests a state change from Off to a state with five running processes.
TEST_F(ProcessCommunicatorTest, ProcessExecutionStateReports)
{
    executedProcesses_.insert((process1));
    EXPECT_CALL(*posixInterface_, ppoll).WillOnce(testing::Return(1));
    ON_CALL(*posixInterface_, waitpid(::testing::An<int*>(), ::testing::An<int>()))
        .WillByDefault(::testing::Invoke([](int*, int options) -> pid_t {
            EXPECT_EQ(options, WNOHANG);
            return 1;
        }));

    processCommunicator_.ProcessExecutionStateReports();
}

}  // namespace test
