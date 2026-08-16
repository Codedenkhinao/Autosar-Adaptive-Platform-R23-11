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

/// @file

#include "ara/exec/internal/task_queue.h"

#include "ara/log/logger.h"

namespace ara
{
namespace exec
{
namespace internal
{

namespace
{
ara::log::Logger& GetLogger()
{
    static ara::log::Logger& logger
        = ara::log::CreateLogger("TSKQ", "Execution Management Task Queue", ara::log::LogLevel::kInfo);
    return logger;
}
}  // namespace

TaskQueue::TaskQueue()
{
    std::thread taskThread(std::bind(&TaskQueue::ThreadFunc, this));
    taskThread_.swap(taskThread);
}

TaskQueue::~TaskQueue()
{
    needExitFlag_.store(true);
    taskThread_.join();
}

void TaskQueue::ThreadFunc()
{
    while (needExitFlag_.load() == false) {
        try {
            std::unique_lock<std::mutex> lock(queueMtx_);
            if (!tasks_.empty()) {
                Task& task = tasks_.front();

                try {
                    task();
                } catch (const std::exception& ex) {
                    GetLogger().LogError() << "Task failed with exception" << ex.what();
                }

                tasks_.pop_front();
            }

            static const std::chrono::milliseconds kTaskTimeout(100U);
            taskThreadAlarm_.wait_for(lock, kTaskTimeout);
        } catch (const std::exception& ex) {
            GetLogger().LogFatal() << "Unexpected exception: " << ex.what();
            return;
        }
    }
}

void TaskQueue::AddNewTask(TaskQueue::Task&& task)
{
    if (needExitFlag_.load() == true) {
        // The task is ignored
        return;
    }

    {
        std::lock_guard<std::mutex> lock(queueMtx_);
        tasks_.push_back(std::move(task));
    }

    taskThreadAlarm_.notify_one();
}

}  // namespace internal
}  // namespace exec
}  // namespace ara
