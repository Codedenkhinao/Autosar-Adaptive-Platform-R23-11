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

#ifndef COM_LOGICAL_LINK_CLL_APP_NOTIFIER_TASK_H_
#define COM_LOGICAL_LINK_CLL_APP_NOTIFIER_TASK_H_

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>

#include "com_logical_link/com_logical_link.h"
#include "dpduapi/interface.h"
#include "logging/logging.h"

/// @brief Thread for notificating application
class CllAppNotifierTask
{
public:
    typedef std::function<void(T_PDU_EVT_DATA eventType, void* pCllTag)> CllAppHandlerType;
    CllAppNotifierTask()
        : cond_()
        , invokeCallback_(false)
        , shutdown_(false)
    { }
    ~CllAppNotifierTask()
    {
        shutdown();
    }

    /// @brief Notifies thread
    void notify()
    {
        invokeCallback_ = true;
        cond_.notify_one();
        PduApiLogger::LogInfo() << "CllAppNotifierApp: Notifing thread";
    };

    /// @brief Shutdown thread
    void shutdown()
    {
        PduApiLogger::LogInfo() << "CllAppNotifierApp: Signaling shutdown to thread";
        shutdown_ = true;
        cond_.notify_one();
        if (task_.joinable()) {
            PduApiLogger::LogInfo() << "CllAppNotifierApp: Waiting for thread to shutdown";
            task_.join();
        }
        PduApiLogger::LogInfo() << "CllAppNotifierApp: Thread shutdown";
    }

    /// @brief Registers callback used in task routine and starts thread
    /// @param callbackFunc function used as callback
    /// @return PDU_ERR_FCT_FAILED if a callback is already registered
    ///         PDU_STATUS_NOERROR if not
    T_PDU_ERROR registerCallback(CllAppHandlerType callbackFunc, void* pCllTag)
    {
        if (eventCallback_ != nullptr) {
            PduApiLogger::LogError() << "CllAppNotifierApp: Application callback already registered!";
            return PDU_ERR_FCT_FAILED;
        }
        pCllTag_ = pCllTag;
        eventCallback_ = callbackFunc;
        task_ = std::thread(&CllAppNotifierTask::run, this);
        PduApiLogger::LogInfo() << "CllAppNotifierApp: Callback registered!";
        return PDU_STATUS_NOERROR;
    }

private:
    /// @brief Task routine
    void run()
    {
        PduApiLogger::LogInfo() << "CllAppNotifierApp: Notifier thread started!";
        while (true) {
            std::unique_lock<std::mutex> mlock(mutex_);
            cond_.wait(mlock, [this] { return invokeCallback_ || shutdown_; });
            if (!shutdown_) {
                invokeCallback_ = false;
                eventCallback_(PDU_EVT_DATA_AVAILABLE, pCllTag_);
            } else {
                break;
            }
        }
        PduApiLogger::LogInfo() << "CllAppNotifierApp: Notifier thread exiting!";
    }
    /// @brief Callback used in task routine to inform app
    CllAppHandlerType eventCallback_;

    /// @brief thread object of the task
    std::thread task_;

    /// @brief Mutex for condition variable
    mutable std::mutex mutex_;

    /// @brief Condition variable for task routine control
    std::condition_variable cond_;

    /// @brief Flag for callback invokation
    std::atomic<bool> invokeCallback_;

    /// @brief Flag for thread shutdown
    std::atomic<bool> shutdown_;
    /// @brief Application specific custom tag
    void* pCllTag_;
};

#endif  // COM_LOGICAL_LINK_CLL_APP_NOTIFIER_TASK_H_
