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

#ifndef CLL_PROCESSOR_TRANSCEIVER_QUEUE_H_
#define CLL_PROCESSOR_TRANSCEIVER_QUEUE_H_

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include "ara/core/optional.h"

///@brief Thread-safe queue with shutdown mechanism
template <typename T>
class TransceiverTaskQueue
{
public:
    TransceiverTaskQueue()
        : itemAvailable_()
        , shutdown_(false){};
    ~TransceiverTaskQueue();

    ///@brief Gets front elem from queue and pops
    ///@return Returns a value if no shutdown is needed, {} otherwise
    ara::core::Optional<T> front_and_pop();

    ///@brief Pushs new elem to queue
    ///@param item item to push to queue
    void push_back(const T& item);

    ///@brief shutdown all reading threads
    void shutdown();

    ///@brief Get the size of queue
    ///@return Returns current size of queue
    int size();

private:
    ///@brief Queue which is used internally
    std::deque<T> queue_;

    ///@brief Mutex to safely access queue
    std::mutex mutex_;

    ///@brief Condition variable to notify waiting threads
    std::condition_variable itemAvailable_;

    ///@brief Flag for shutdown
    std::atomic<bool> shutdown_;
};

template <typename T>
TransceiverTaskQueue<T>::~TransceiverTaskQueue()
{ }

template <typename T>
ara::core::Optional<T> TransceiverTaskQueue<T>::front_and_pop()
{
    std::unique_lock<std::mutex> mlock(mutex_);
    while (queue_.empty() && !shutdown_) {
        itemAvailable_.wait(mlock);
    }

    if (!queue_.empty() && !shutdown_) {
        T elem = queue_.front();
        queue_.pop_front();
        return {elem};
    }

    return {};
}

template <typename T>
void TransceiverTaskQueue<T>::push_back(const T& item)
{
    std::unique_lock<std::mutex> mlock(mutex_);
    queue_.push_back(item);
    mlock.unlock();  // unlock before notification to minimize mutex con
    itemAvailable_.notify_one();  // notify one waiting thread
}

template <typename T>
void TransceiverTaskQueue<T>::shutdown()
{
    shutdown_ = true;
    itemAvailable_.notify_all();
}

template <typename T>
int TransceiverTaskQueue<T>::size()
{
    std::unique_lock<std::mutex> mlock(mutex_);
    constexpr int size = queue_.size();
    mlock.unlock();
    return size;
}

#endif  // CLL_PROCESSOR_TRANSCEIVER_QUEUE_H_
