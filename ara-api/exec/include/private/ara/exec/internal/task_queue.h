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

#ifndef ARA_EXEC_TASK_QUEUE_H_
#define ARA_EXEC_TASK_QUEUE_H_

#include <list>
#include <mutex>
#include <thread>
#include <atomic>
#include <functional>
#include <type_traits>
#include <condition_variable>

namespace ara
{
namespace exec
{
namespace internal
{

///
/// @brief Helper class for movable functions
/// Instances of MovableFunction are Movable but not Copyable.
///
template <typename T>
class MovableFunction : public std::function<T>
{
public:
    MovableFunction() noexcept = default;
    MovableFunction(std::nullptr_t) noexcept
        : Base(nullptr)
    { }

    template <typename Func>
    MovableFunction(Func&& f)
        : Base(Wrapper<Func>{std::forward<Func>(f)})
    { }

    MovableFunction(MovableFunction&&) = default;
    MovableFunction& operator=(MovableFunction&&) = default;

    MovableFunction& operator=(std::nullptr_t)
    {
        Base::operator=(nullptr);
        return *this;
    }

    template <typename Func>
    MovableFunction& operator=(Func&& f)
    {
        Base::operator=(Wrapper<Func>{std::forward<Func>(f)});
        return *this;
    }

    using Base = std::function<T>;
    using Base::operator();

private:
    template <typename Func, typename Enabler = void>
    struct Wrapper;

    // Specialization for CopyConstructible Func
    template <typename Func>
    struct Wrapper<Func, std::enable_if_t<std::is_copy_constructible<Func>::value>>
    {
        Func fn_;

        template <typename... Args>
        auto operator()(Args&&... args)
        {
            return fn_(std::forward<Args>(args)...);
        }
    };

    // Specialization for MoveConstructible-only Func
    template <typename Func>
    struct Wrapper<Func,
        std::enable_if_t<!std::is_copy_constructible<Func>::value && std::is_move_constructible<Func>::value>>
    {
        Wrapper(Func&& fn)
            : fn_(std::forward<Func>(fn))
        { }

        Wrapper(Wrapper&&) = default;
        Wrapper& operator=(Wrapper&&) = default;

        // This function is instantiated by std::function and is never called
        Wrapper(const Wrapper& rhs)
            : fn_(const_cast<Func&&>(rhs.fn_))
        {
            throw 0;
        }

        template <typename... Args>
        auto operator()(Args&&... args)
        {
            return fn_(std::forward<Args>(args)...);
        }

    private:
        Func fn_;
    };
};

///
/// @brief The TaskQueue class
/// The class represents a background task executor.
///
class TaskQueue final
{
public:
    typedef MovableFunction<void()> Task;

    TaskQueue();
    ~TaskQueue();

    TaskQueue(const TaskQueue&) = delete;
    TaskQueue& operator=(TaskQueue&) = delete;
    TaskQueue& operator=(const TaskQueue&) = delete;
    TaskQueue& operator=(TaskQueue&&) = delete;
    TaskQueue(TaskQueue&&) = delete;

    void AddNewTask(Task&& task);

private:
    void ThreadFunc();

    std::mutex queueMtx_;
    std::list<Task> tasks_;
    std::thread taskThread_;
    std::atomic_bool needExitFlag_;
    std::condition_variable taskThreadAlarm_;
};

}  // namespace internal
}  // namespace exec
}  // namespace ara

#endif  // ARA_EXEC_TASK_QUEUE_H_
