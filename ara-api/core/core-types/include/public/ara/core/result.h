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

#ifndef APD_ARA_CORE_RESULT_H_
#define APD_ARA_CORE_RESULT_H_

#include "ara/core/error_code.h"
#include "ara/core/optional.h"
#include "ara/core/abort.h"

#include <utility>
#include <memory>
#include <type_traits>

namespace ara
{
namespace core
{

namespace internal
{

// This class holds the actual low-level union, and manage copying, moving, and destruction of it.
template <typename T,
    typename E,
    bool TrivialDestructor = std::is_trivially_destructible<T>::value&& std::is_trivially_destructible<E>::value>
struct ResultStorage final
{
    explicit ResultStorage(T const& t)
        : mValue(t)
        , mIsValue(true)
    { }

    explicit ResultStorage(T&& t)
        : mValue(std::move(t))
        , mIsValue(true)
    { }

    explicit ResultStorage(E const& e)
        : mError(e)
        , mIsValue(false)
    { }

    explicit ResultStorage(E&& e)
        : mError(std::move(e))
        , mIsValue(false)
    { }

    /// @uptrace{SWS_CORE_00725, e923a65ce1be92b233593e44e43992728b28273f}
    /// @uptrace{SWS_CORE_00825, 01725584aef76d024ae70b2afa68fdb196710b86}
    ResultStorage(ResultStorage const& other)
        : mIsValue(other.mIsValue)
    {
        if (mIsValue) {
            new (&mValue) T(other.mValue);
        } else {
            new (&mError) E(other.mError);
        }
    }

    /// @uptrace{SWS_CORE_00726, 9206e314974d5213b7e5124fcec394a9c0d22496}
    /// @uptrace{SWS_CORE_00826, 958bec379b35eebf41a03e5436f1bf126df4e826}
    ResultStorage(ResultStorage&& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_constructible<E>::value)
        : mIsValue(other.mIsValue)
    {
        if (mIsValue) {
            new (&mValue) T(std::move(other.mValue));
        } else {
            new (&mError) E(std::move(other.mError));
        }
    }

    /// @uptrace{SWS_CORE_00741, aeeaabc88f2117c8e85d2a909f9627430cc75009}
    /// @uptrace{SWS_CORE_00841, f17c67f895bbdfa45c1e6353ce24fe38226ece44}
    ResultStorage& operator=(ResultStorage const& other)
    {
        if (mIsValue && other.mIsValue) {
            mValue = other.mValue;
        } else if (!mIsValue && !other.mIsValue) {
            mError = other.mError;
        } else {
            if (other.mIsValue) {
                mError.~E();
                new (&mValue) T(other.mValue);
                mIsValue = true;
            } else {
                mValue.~T();
                new (&mError) E(other.mError);
                mIsValue = false;
            }
        }
        return *this;
    }

    /// @uptrace{SWS_CORE_00742, 5ac4474b52a2dc960e47a8bba03e5e1246014d57}
    /// @uptrace{SWS_CORE_00842, a32e21ba7ea8f47120097db4c076175d402cdec2}
    ResultStorage& operator=(ResultStorage&& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_assignable<T>::value&&
            std::is_nothrow_move_constructible<E>::value&& std::is_nothrow_move_assignable<E>::value)
    {
        if (mIsValue && other.mIsValue) {
            mValue = std::move(other.mValue);
        } else if (!mIsValue && !other.mIsValue) {
            mError = std::move(other.mError);
        } else {
            if (other.mIsValue) {
                mError.~E();
                new (&mValue) T(std::move(other.mValue));
                mIsValue = true;
            } else {
                mValue.~T();
                new (&mError) E(std::move(other.mError));
                mIsValue = false;
            }
        }
        return *this;
    }

    /// @uptrace{SWS_CORE_00727}
    /// @uptrace{SWS_CORE_00827}
    ~ResultStorage()
    {
        if (mIsValue) {
            mValue.~T();
        } else {
            mError.~E();
        }
    }

    void Swap(ResultStorage& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_assignable<T>::value&&
            std::is_nothrow_move_constructible<E>::value&& std::is_nothrow_move_assignable<E>::value)
    {
        using std::swap;

        if (mIsValue && other.mIsValue) {
            swap(mValue, other.mValue);
        } else if (!mIsValue && !other.mIsValue) {
            swap(mError, other.mError);
        } else {
            if (other.mIsValue) {
                E tmp(std::move(mError));
                mError.~E();
                new (&mValue) T(std::move(other.mValue));
                other.mValue.~T();
                new (&other.mError) E(std::move(tmp));
            } else {
                E tmp(std::move(other.mError));
                other.mError.~E();
                new (&other.mValue) T(std::move(mValue));
                mValue.~T();
                new (&mError) E(std::move(tmp));
            }
            swap(mIsValue, other.mIsValue);
        }
    }

    union
    {
        T mValue;
        E mError;
    };
    bool mIsValue;
};

template <typename T, typename E>
struct ResultStorage<T,
    E,
    true  // TrivialDestructor
    >
    final
{
    constexpr explicit ResultStorage(T const& t)
        : mValue(t)
        , mIsValue(true)
    { }

    constexpr explicit ResultStorage(T&& t)
        : mValue(std::move(t))
        , mIsValue(true)
    { }

    constexpr explicit ResultStorage(E const& e)
        : mError(e)
        , mIsValue(false)
    { }

    constexpr explicit ResultStorage(E&& e)
        : mError(std::move(e))
        , mIsValue(false)
    { }

    ResultStorage(ResultStorage const& other)
        : mIsValue(other.mIsValue)
    {
        if (mIsValue) {
            new (&mValue) T(other.mValue);
        } else {
            new (&mError) E(other.mError);
        }
    }

    ResultStorage(ResultStorage&& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_constructible<E>::value)
        : mIsValue(other.mIsValue)
    {
        if (mIsValue) {
            new (&mValue) T(std::move(other.mValue));
        } else {
            new (&mError) E(std::move(other.mError));
        }
    }

    ResultStorage& operator=(ResultStorage const& other)
    {
        if (mIsValue && other.mIsValue) {
            mValue = other.mValue;
        } else if (!mIsValue && !other.mIsValue) {
            mError = other.mError;
        } else {
            if (other.mIsValue) {
                mError.~E();
                new (&mValue) T(other.mValue);
                mIsValue = true;
            } else {
                mValue.~T();
                new (&mError) E(other.mError);
                mIsValue = false;
            }
        }
        return *this;
    }

    ResultStorage& operator=(ResultStorage&& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_assignable<T>::value&&
            std::is_nothrow_move_constructible<E>::value&& std::is_nothrow_move_assignable<E>::value)
    {
        if (mIsValue && other.mIsValue) {
            mValue = std::move(other.mValue);
        } else if (!mIsValue && !other.mIsValue) {
            mError = std::move(other.mError);
        } else {
            if (other.mIsValue) {
                mError.~E();
                new (&mValue) T(std::move(other.mValue));
                mIsValue = true;
            } else {
                mValue.~T();
                new (&mError) E(std::move(other.mError));
                mIsValue = false;
            }
        }
        return *this;
    }

    void Swap(ResultStorage& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_assignable<T>::value&&
            std::is_nothrow_move_constructible<E>::value&& std::is_nothrow_move_assignable<E>::value)
    {
        using std::swap;

        if (mIsValue && other.mIsValue) {
            swap(mValue, other.mValue);
        } else if (!mIsValue && !other.mIsValue) {
            swap(mError, other.mError);
        } else {
            if (other.mIsValue) {
                E tmp(std::move(mError));
                mError.~E();
                new (&mValue) T(std::move(other.mValue));
                other.mValue.~T();
                new (&other.mError) E(std::move(tmp));
            } else {
                E tmp(std::move(other.mError));
                other.mError.~E();
                new (&other.mValue) T(std::move(mValue));
                mValue.~T();
                new (&mError) E(std::move(tmp));
            }
            swap(mIsValue, other.mIsValue);
        }
    }

    /// @uptrace{SWS_CORE_00727}
    /// @uptrace{SWS_CORE_00827}
    ~ResultStorage() = default;

    union
    {
        T mValue;
        E mError;
    };
    bool mIsValue;
};

}  // namespace internal

/// @uptrace{SWS_CORE_00701, 0957d97198d3faa7c4c26c6de0f679429615697d}
template <typename T, typename E = ErrorCode>
class Result final
{
    internal::ResultStorage<T, E> mStorage;

    template <typename U, typename... Args>
    struct has_as_first_checker;

    template <typename U>
    struct has_as_first_checker<U> : std::false_type
    { };

    template <typename U, typename... Args>
    struct has_as_first_checker<U, U, Args...> : std::true_type
    { };

    template <typename U, typename A, typename... Args>
    struct has_as_first_checker<U, A, Args...> : std::false_type
    { };

    template <typename U, typename... Args>
    struct has_as_first
        : public has_as_first_checker<typename std::remove_reference<U>::type,
              typename std::remove_reference<Args>::type...>
    { };

public:
    /// @uptrace{SWS_CORE_00711, 455f617d65e68e1e0351f81a52dc231d878cb2f0}
    using value_type = T;

    /// @uptrace{SWS_CORE_00712, e40161337b8c908b945d099e299e78bd123e3d3e}
    using error_type = E;

    /// @uptrace{SWS_CORE_00731, 3d3913013dbc354282459d43e0a321dc6641444b}
    static Result FromValue(const T& t)
    {
        return Result(t);
    }

    /// @uptrace{SWS_CORE_00732, fa9bb966510892ca23ab4623483c672e93ea9b48}
    static Result FromValue(T&& t)
    {
        return Result(std::move(t));
    }

    /// @uptrace{SWS_CORE_00733, a6abb10fa3ce8199b90716ff17e4ad73207da66a}
    template <typename... Args,
        typename = typename std::enable_if<true  //
            && std::is_constructible<T, Args&&...>::value  //
            && !has_as_first<T, Args...>::value  //
            && !has_as_first<Result, Args...>::value  //
            >::type  //
        >
    static Result FromValue(Args&&... args)
    {
        return Result(T{std::forward<Args>(args)...});
    }

    /// @uptrace{SWS_CORE_00734, 18ea2c3884287fcb514e5fb9d883f3d0bc337306}
    static Result FromError(const E& e)
    {
        return Result(e);
    }

    /// @uptrace{SWS_CORE_00735, 61068562b77a3daeb408d09cbb06107a47d5058a}
    static Result FromError(E&& e)
    {
        return Result(std::move(e));
    }

    /// @uptrace{SWS_CORE_00736, 001a0f1667f57e79c6389de28ce2d3c0937ef824}
    template <typename... Args,
        typename = typename std::enable_if<true  //
            && std::is_constructible<E, Args&&...>::value  //
            && !has_as_first<E, Args...>::value  //
            && !has_as_first<Result, Args...>::value  //
            >::type  //
        >
    static Result FromError(Args&&... args)
    {
        return Result(E{std::forward<Args>(args)...});
    }

    /// @uptrace{SWS_CORE_00721, bc18c7c62114fca114b1c42d5db5f5b62ffe901e}
    constexpr Result(const T& t)
        : mStorage(t)
    { }

    /// @uptrace{SWS_CORE_00722, 306330b9ecd125706ea2184ae6197431a3019725}
    constexpr Result(T&& t)
        : mStorage(std::move(t))
    { }

    /// @uptrace{SWS_CORE_00723, 31e794cbd353089489ead9a8ec7b74a1e082006e}
    constexpr explicit Result(const E& e)
        : mStorage(e)
    { }

    /// @uptrace{SWS_CORE_00724, e99ec9f56b8463354dc3f4e3f728debea81c9a40}
    constexpr explicit Result(E&& e)
        : mStorage(std::move(e))
    { }

    /// @uptrace{SWS_CORE_00743, 11d6c36f498d1f23f03dd9d932dbf6e82a4f6ed6}
    template <typename... Args>
    void EmplaceValue(Args&&... args)
    {
        if (HasValue()) {
            mStorage.mValue.~T();
        } else {
            mStorage.mError.~E();
            mStorage.mIsValue = true;
        }
        new (&mStorage.mValue) T(std::forward<Args>(args)...);
    }

    /// @uptrace{SWS_CORE_00744, 9109b6a8711923578c3c785116644ac62c0c4b13}
    template <typename... Args>
    void EmplaceError(Args&&... args)
    {
        if (HasValue()) {
            mStorage.mValue.~T();
            mStorage.mIsValue = false;
        } else {
            mStorage.mError.~E();
        }
        new (&mStorage.mError) E(std::forward<Args>(args)...);
    }

    /// @uptrace{SWS_CORE_00745, 8a9e620b7244d86f69472761a9870aa24160c840}
    void Swap(Result& other) noexcept(
        std::is_nothrow_move_constructible<T>::value&& std::is_nothrow_move_assignable<T>::value&&
            std::is_nothrow_move_constructible<E>::value&& std::is_nothrow_move_assignable<E>::value)
    {
        mStorage.Swap(other.mStorage);
    }

    /// @uptrace{SWS_CORE_00751, 6b4935b0eaf108d2669dd1dfd2013ffcd5dec385}
    bool HasValue() const noexcept
    {
        return mStorage.mIsValue;
    }

    /// @uptrace{SWS_CORE_00752, bfe0584ddec4e816e6ce81d865fa1faa8560fc2f}
    explicit operator bool() const noexcept
    {
        return HasValue();
    }

    /// @uptrace{SWS_CORE_00753, a8fe91c9a05023f53f6f2cf5e1e2cc530fa76eeb}
    const T& operator*() const&
    {
        return mStorage.mValue;
    }

    /// @uptrace{SWS_CORE_00759, 50ebc7e56af7bbf09402c2cfa1e30748322e8f30}
    T&& operator*() &&
    {
        return std::move(mStorage.mValue);
    }

    /// @uptrace{SWS_CORE_00754, cbfa0d2dff0966a4e1d4a57479df3a55ccb5bd64}
    const T* operator->() const
    {
        return std::addressof(mStorage.mValue);
    }

    /// @uptrace{SWS_CORE_00755, bc8f14c974fd047ae5730d0317326d794a889b5f}
    const T& Value() const&
    {
        if (mStorage.mIsValue)
            return mStorage.mValue;
        Abort("not a value");
    }

    /// @uptrace{SWS_CORE_00756, 9162fb223cf5cd15e4649fa7134ced5a4daddbda}
    T&& Value() &&
    {
        if (mStorage.mIsValue)
            return std::move(mStorage.mValue);
        Abort("not a value");
    }

    /// @uptrace{SWS_CORE_00757, 598ce730278f87551c351a6299d9c43c177cf0cd}
    const E& Error() const&
    {
        if (!mStorage.mIsValue)
            return mStorage.mError;
        Abort("not an error");
    }

    /// @uptrace{SWS_CORE_00758, 937893c14a25ab10867aad13e7463ea5e9acbcfd}
    E&& Error() &&
    {
        if (!mStorage.mIsValue)
            return std::move(mStorage.mError);
        Abort("not an error");
    }

    /// @uptrace{SWS_CORE_00770, d112f1d2b6b27b19f75cae220931567745f186c9}
    Optional<T> Ok() const&
    {
        return HasValue() ? Optional<T>(Value()) : nullopt;
    }

    /// @uptrace{SWS_CORE_00771, 1a9e4efa6e8955df9957a257a539e899cd6d024b}
    Optional<T> Ok() &&
    {
        return HasValue() ? Optional<T>(std::move(Value())) : nullopt;
    }

    /// @uptrace{SWS_CORE_00772, 55fd2bb48a048b3abf445744c5cf4b058bc151ee}
    Optional<E> Err() const&
    {
        return HasValue() ? nullopt : Optional<E>(Error());
    }

    /// @uptrace{SWS_CORE_00773, 395dd8904a2ae88a5690b8e3bbd4b0a52c6b080e }
    Optional<E> Err() &&
    {
        return HasValue() ? nullopt : Optional<E>(std::move(Error()));
    }

    /// @uptrace{SWS_CORE_00761, 9ca1e328c03630cb91d60516e5c8edfebda06a93}
    template <typename U>
    T ValueOr(U&& defaultValue) const&
    {
        return HasValue() ? Value() : static_cast<T>(std::forward<U>(defaultValue));
    }

    /// @uptrace{SWS_CORE_00762, d3426ce2f630e1983c8202ef19b75bdb95a74cee}
    template <typename U>
    T ValueOr(U&& defaultValue) &&
    {
        return HasValue() ? std::move(Value()) : static_cast<T>(std::forward<U>(defaultValue));
    }

    /// @uptrace{SWS_CORE_00763, 3abaacca32b19c4ba4298db0437b452364ad5a1d}
    template <typename G>
    E ErrorOr(G&& defaultError) const&
    {
        return HasValue() ? static_cast<E>(std::forward<G>(defaultError)) : Error();
    }

    /// @uptrace{SWS_CORE_00764, a8f84dbebde098a1e18df39f6832029250a737c5}
    template <typename G>
    E ErrorOr(G&& defaultError) &&
    {
        return HasValue() ? static_cast<E>(std::forward<G>(defaultError)) : std::move(Error());
    }

    /// @uptrace{SWS_CORE_00765, a4453ccbd32e65c3ec0d5e03b2cbaabab8a87c77}
    template <typename G>
    bool CheckError(G&& error) const
    {
        return HasValue() ? false : (Error() == static_cast<E>(std::forward<G>(error)));
    }

#ifndef ARA_NO_EXCEPTIONS
    /// @uptrace{SWS_CORE_00766, b6ff98c8e8a0844282c25d6eec4b13e349a2022e}
    const T& ValueOrThrow() const& noexcept(false)
    {
        if (HasValue())
            return Value();
        Error().ThrowAsException();
    }

    /// @uptrace{SWS_CORE_00769, 7f811242c8ebe058fb493629ca27a144b0bb39e4}
    T&& ValueOrThrow() && noexcept(false)
    {
        if (HasValue())
            return std::move(mStorage.mValue);
        Error().ThrowAsException();
    }
#endif

    /// @uptrace{SWS_CORE_00767, 728989c1f8f312c0a155b10853f4639ec2142d42}
    template <typename F>
    T Resolve(F&& f) const
    {
        return HasValue() ? Value() : std::forward<F>(f)(Error());
    }

private:
    /// @brief Trait that detects whether a type is a Result<...>
    template <typename U>
    struct is_result : std::false_type
    { };

    template <typename U, typename G>
    struct is_result<Result<U, G>> : std::true_type
    { };

    template <typename F>
    using CallableReturnsResult = std::enable_if_t<is_result<std::result_of_t<F(T const&)>>::value>;

    template <typename F>
    using CallableReturnsNoResult = std::enable_if_t<!is_result<std::result_of_t<F(T const&)>>::value>;

public:
    /// @uptrace{SWS_CORE_00768, a54b7fc8e257cf5e8d87e003b186c9d8130276a0}
    template <typename F, typename = CallableReturnsResult<F>>
    auto Bind(F&& f) const -> decltype(f(Value()))
    {
        using U = decltype(f(Value()));
        return HasValue() ? std::forward<F>(f)(Value()) : U(Error());
    }

    /// @uptrace{SWS_CORE_00768, fd07c0e93a238ad8b662d20ca4f1fc3879e9aa81}
    template <typename F, typename = CallableReturnsNoResult<F>>
    auto Bind(F&& f) const -> Result<decltype(f(Value())), E>
    {
        using U = decltype(f(Value()));
        using R = Result<U, E>;
        return HasValue() ? std::forward<F>(f)(Value()) : R(Error());
    }

    template <typename, typename>
    friend class Result;
};

/// @uptrace{SWS_CORE_00801, 61dc2e134935438649d0b2122fcbf4f557db477b}
template <typename E>
class Result<void, E> final
{
    struct Dummy
    { };

    using T = Dummy;

    internal::ResultStorage<Dummy, E> mStorage;

public:
    /// @uptrace{SWS_CORE_00811, 9a158f6c68c2c8e4c162585439c6b82d8b323552}
    using value_type = void;

    /// @uptrace{SWS_CORE_00812, 66641851d832abd0f18ceb2ca7fed5b0f925ca59}
    using error_type = E;

    /// @uptrace{SWS_CORE_00831, 8429d4291fc12d7817bba47110d697aac30bcd13}
    static Result FromValue() noexcept
    {
        return Result();
    }

    /// @uptrace{SWS_CORE_00834, a918ef15dd76038a4f9c6969f64ab24c31135cdd}
    static Result FromError(const E& e)
    {
        return Result(e);
    }

    /// @uptrace{SWS_CORE_00835, 7c2f193b7ee9d3ea23f29039154cdc47148c4eae}
    static Result FromError(E&& e)
    {
        return Result(std::move(e));
    }

    /// @uptrace{SWS_CORE_00836, ae9c56911e472e3bd9409fc0bd893cb8637ac25b}
    template <typename... Args>
    static Result FromError(Args&&... args)
    {
        return Result(E{std::forward<Args>(args)...});
    }

    /// @uptrace{SWS_CORE_00821, 605ac4acdd61a1b2632700b8da97a207556f4b11}
    Result() noexcept
        : mStorage(Dummy{})
    { }

    /// @uptrace{SWS_CORE_00823, f2a1f189bb855b1d246faf2f86f51223aa825c0b}
    explicit Result(const E& e)
        : mStorage(e)
    { }

    /// @uptrace{SWS_CORE_00824, cdf6ecf58347a6525ef4f5754aac292f727a40d4}
    explicit Result(E&& e)
        : mStorage(std::move(e))
    { }

    /// @uptrace{SWS_CORE_00843, 71738af44254d5a43cac371d6f12965728822b0c}
    template <typename... Args>
    void EmplaceValue(Args&&... args) noexcept
    {
        if (HasValue()) {
            mStorage.mValue.~T();
        } else {
            mStorage.mError.~E();
            mStorage.mIsValue = true;
        }
        new (&mStorage.mValue) T(std::forward<Args>(args)...);
    }

    /// @uptrace{SWS_CORE_00844, 695761b963ed7368aa088b9a24a00223ac6f29c9}
    template <typename... Args>
    void EmplaceError(Args&&... args)
    {
        if (HasValue()) {
            mStorage.mValue.~T();
            mStorage.mIsValue = false;
        } else {
            mStorage.mError.~E();
        }
        new (&mStorage.mError) E(std::forward<Args>(args)...);
    }

    /// @uptrace{SWS_CORE_00845, d57ec8a5959aafaed524dcd4cd2c5c462282f568}
    void Swap(Result& other) noexcept(
        std::is_nothrow_move_constructible<E>::value&& std::is_nothrow_move_assignable<E>::value)
    {
        mStorage.Swap(other.mStorage);
    }

    /// @uptrace{SWS_CORE_00851, 3c9eacaba0b14217c6e326d4e108bbcb0e572fec}
    bool HasValue() const noexcept
    {
        return mStorage.mIsValue;
    }

    /// @uptrace{SWS_CORE_00852, c7b4f16df9c02dd1ec526c8bda9fe1f09d530658}
    explicit operator bool() const noexcept
    {
        return HasValue();
    }

    /// @uptrace{SWS_CORE_00853, ed9a4216de5d14c9e900d106345c6e611075d0ab}
    void operator*() const
    {
        return;
    }

    /// @uptrace{SWS_CORE_00855, 110b82eada3dc19ea6abf7a0fb21e37312a4e6af}
    void Value() const
    {
        if (!mStorage.mIsValue) {
            Abort("not a value");
        }
    }

    /// @uptrace{SWS_CORE_00857, c4496a201b8526579f58c1301b93c58af44b04d1}
    const E& Error() const&
    {
        if (!mStorage.mIsValue)
            return mStorage.mError;
        Abort("not an error");
    }

    /// @uptrace{SWS_CORE_00858, f9d2630536a21db22cca3278e5cc3b8d9f110f2d}
    E&& Error() &&
    {
        if (!mStorage.mIsValue)
            return std::move(mStorage.mError);
        Abort("not an error");
    }

    /// @uptrace{SWS_CORE_00868, ba11326bd4e42f1e5aee1bd783f3e9feafbf8616}
    Optional<E> Err() const&
    {
        return HasValue() ? nullopt : Optional<E>(Error());
    }

    /// @uptrace{SWS_CORE_00869, 1ef97e39dcec3c83c8084f2732aaf1c402f9055b}
    Optional<E> Err() &&
    {
        return HasValue() ? nullopt : Optional<E>(std::move(Error()));
    }

    /// @uptrace{SWS_CORE_00861, 6215aee06b486e4b85863a770797d19a80c857ff}
    template <typename U>
    void ValueOr(U&& defaultValue) const
    {
        return HasValue() ? Value() : static_cast<void>(std::forward<U>(defaultValue));
    }

    /// @uptrace{SWS_CORE_00863, 61409ca133613f1b20413ca7cacd3328c6948530}
    template <typename G>
    E ErrorOr(G&& defaultError) const&
    {
        return HasValue() ? static_cast<E>(std::forward<G>(defaultError)) : Error();
    }

    /// @uptrace{SWS_CORE_00864, 11f970f30a8d7deef36f529493e61a057cbd2cb8}
    template <typename G>
    E ErrorOr(G&& defaultError) &&
    {
        return HasValue() ? static_cast<E>(std::forward<G>(defaultError)) : std::move(Error());
    }

    /// @uptrace{SWS_CORE_00865, 53a79eb6352ed1ff1954b05300800c9f9be9b804}
    template <typename G>
    bool CheckError(G&& error) const
    {
        return HasValue() ? false : (Error() == static_cast<E>(std::forward<G>(error)));
    }

#ifndef ARA_NO_EXCEPTIONS
    /// @uptrace{SWS_CORE_00866, 185f8693e19aafe01bc144d2528d8746d01c146c}
    void ValueOrThrow() const noexcept(false)
    {
        if (!HasValue()) {
            Error().ThrowAsException();
        }
    }
#endif

    /// @uptrace{SWS_CORE_00867, 000ed6e118da3fffdc26f7d0557646513896b79b}
    template <typename F>
    void Resolve(F&& f) const
    {
        return HasValue() ? Value() : std::forward<F>(f)(Error());
    }

private:
    /// @brief Trait that detects whether a type is a Result<...>
    template <typename U>
    struct is_result : std::false_type
    { };

    template <typename U, typename G>
    struct is_result<Result<U, G>> : std::true_type
    { };

    template <typename F>
    using CallableReturnsResult = std::enable_if_t<is_result<std::result_of_t<F()>>::value>;

    template <typename F>
    using CallableReturnsNoResult = std::enable_if_t<!is_result<std::result_of_t<F()>>::value>;

public:
    /// @uptrace{SWS_CORE_00870, 216d37320211ffc7199f0f7c14fdcc5ced583a48}
    template <typename F, typename = CallableReturnsResult<F>>
    auto Bind(F&& f) const -> decltype(f())
    {
        using U = decltype(f());
        return HasValue() ? std::forward<F>(f)() : U(Error());
    }

    /// @uptrace{SWS_CORE_00870, 216d37320211ffc7199f0f7c14fdcc5ced583a48}
    template <typename F, typename = CallableReturnsNoResult<F>>
    auto Bind(F&& f) const -> Result<decltype(f()), E>
    {
        using U = decltype(f());
        using R = Result<U, E>;
        return HasValue() ? std::forward<F>(f)() : R(Error());
    }

    template <typename, typename>
    friend class Result;
};

/// @uptrace{SWS_CORE_00796, 95c3ccde4831499cff38051e6f27458cdbd16fed}
template <typename T, typename E>
void swap(Result<T, E>& lhs, Result<T, E>& rhs) noexcept(noexcept(lhs.Swap(rhs)))
{
    lhs.Swap(rhs);
}

// Compare two Result instances

/// @uptrace{SWS_CORE_00780, ee160ec4a89865997a9e333903cafe4054117f88}
template <typename T, typename E>
bool operator==(const Result<T, E>& lhs, const Result<T, E>& rhs)
{
    if (bool(lhs) != bool(rhs))
        return false;
    if (lhs)
        return lhs.Value() == rhs.Value();
    return lhs.Error() == rhs.Error();
}

/// @uptrace{SWS_CORE_00781, 0a857e8802f968729ffd0be27d968677d0d78414}
template <typename T, typename E>
bool operator!=(const Result<T, E>& lhs, const Result<T, E>& rhs)
{
    if (bool(lhs) != bool(rhs))
        return true;
    if (lhs)
        return lhs.Value() != rhs.Value();
    return lhs.Error() != rhs.Error();
}

// Compare Result with a T

/// @uptrace{SWS_CORE_00782, 3e20b3cdc628b610307c33f89b7e1c6098a0beef}
template <typename T, typename E>
bool operator==(const Result<T, E>& lhs, const T& rhs)
{
    return lhs ? *lhs == rhs : false;
}

/// @uptrace{SWS_CORE_00783, a45191b21a166ded0cac4e64207fabe97b7f38a8}
template <typename T, typename E>
bool operator==(const T& lhs, const Result<T, E>& rhs)
{
    return rhs ? lhs == *rhs : false;
}

/// @uptrace{SWS_CORE_00784, aa2b3c999f6d4d17413c12e531794821ef4b81fd}
template <typename T, typename E>
bool operator!=(const Result<T, E>& lhs, const T& rhs)
{
    return lhs ? *lhs != rhs : true;
}

/// @uptrace{SWS_CORE_00785, 44c47528b13b855fb7df8aacb990bb1533736c9b}
template <typename T, typename E>
bool operator!=(const T& lhs, const Result<T, E>& rhs)
{
    return rhs ? lhs != *rhs : true;
}

// Compare Result with an E

/// @uptrace{SWS_CORE_00786, eb1e821bf38aed19d7b869033029397ce8e703f3}
template <typename T, typename E>
bool operator==(const Result<T, E>& lhs, const E& rhs)
{
    return lhs ? false : lhs.Error() == rhs;
}

/// @uptrace{SWS_CORE_00787, fa1637841fd132426f4e28f2022247dbe23cbcce}
template <typename T, typename E>
bool operator==(const E& lhs, const Result<T, E>& rhs)
{
    return rhs ? false : lhs == rhs.Error();
}

/// @uptrace{SWS_CORE_00788, 445769eb86836cefc03b310493b7c06c8fb86032}
template <typename T, typename E>
bool operator!=(const Result<T, E>& lhs, const E& rhs)
{
    return lhs ? true : lhs.Error() != rhs;
}

/// @uptrace{SWS_CORE_00789, 8696b5abc2f9097889c77706c55acec31800300b}
template <typename T, typename E>
bool operator!=(const E& lhs, const Result<T, E>& rhs)
{
    return rhs ? true : lhs != rhs.Error();
}

}  // namespace core
}  // namespace ara

#endif  // APD_ARA_CORE_RESULT_H_
