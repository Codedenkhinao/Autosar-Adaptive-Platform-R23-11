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
 * @brief This file contains the stream based message handler.
 *
 * @attention Due to limitation of the C++ language, some internal implementation
 * (e.g. the function bodies) are coded directly into this header file.
 * Such code is NOT meant to be used or referred to by a user directly,
 * and is subject to CHANGE WITHOUT NOTICE.
 * Therefore DO NOT DEPEND ON any implementation details!
 */

#ifndef APD_ARA_LOG_LOG_STREAM_H_
#define APD_ARA_LOG_LOG_STREAM_H_

#include "ara/core/string_view.h"
#include "ara/core/error_code.h"
#include "ara/core/string.h"
#include "ara/core/instance_specifier.h"
#include "ara/core/span.h"

#include "ara/log/common.h"

#include <chrono>
#include <iomanip>
#include <sstream>
#include <type_traits>
#include <utility>

namespace ara
{
namespace log
{

/// @uptrace{SWS_LOG_00206, 988f4369fdaefc2c8027fbc296b75d04c99be63d}
enum class Fmt : std::uint16_t
{
    kDefault = 0,  ///< implementation-defined formatting
    kDec = 1,  ///< decimal (signed/unsigned)
    kOct = 2,  ///< octal
    kHex = 3,  ///< hexadecimal
    kBin = 4,  ///< binary
    kDecFloat = 5,  ///< decimal float (like printf "%f")
    kEngFloat = 6,  ///< engineering float (like printf "%e")
    kHexFloat = 7,  ///< hex float (like printf "%a")
    kAutoFloat = 8,  ///< automatic "shortest" float (like printf "%g")
};

/// @uptrace{SWS_LOG_00207, 1b618347e99fe8ccfd3f6a43dac3208312772f73}
struct Format final
{
    /// @uptrace{SWS_LOG_00225, ef441829a14f5a58c167401ebdd2c480f054b17b}
    Fmt fmt;

    /// @uptrace{SWS_LOG_00226, 637873873883564ce6dd942e54a9ad44787c9deb}
    std::uint16_t precision;
};

/// @uptrace{SWS_LOG_00208, 07c4af5bf772791e0a733524637945caf2ff4da8}
constexpr Format Dflt() noexcept
{
    return Format{Fmt::kDefault, 0};
}

/// @uptrace{SWS_LOG_00209, 575467e6b4c05aff207bf19234f328facb268ff5}
constexpr Format Hex() noexcept
{
    return Format{Fmt::kHex, 65535};
}

/// @uptrace{SWS_LOG_00210, de72dc08a4b49faf6e4edc237d5b3e16b18275d0}
constexpr Format Hex(std::uint16_t precision) noexcept
{
    return Format{Fmt::kHex, precision};
}

/// @uptrace{SWS_LOG_00211, 2941672655559d13a3dc54c1eae7bc8ebd6d8271}
constexpr Format Dec() noexcept
{
    return Format{Fmt::kDec, 65535};
}

/// @uptrace{SWS_LOG_00212, 769591e8b2f8305d3932975f10486ab31222de4a}
constexpr Format Dec(std::uint16_t precision) noexcept
{
    return Format{Fmt::kDec, precision};
}

/// @uptrace{SWS_LOG_00213, d76bf1adde60e9ffe72069e682a88b6b14a797cf}
constexpr Format Oct() noexcept
{
    return Format{Fmt::kOct, 65535};
}

/// @uptrace{SWS_LOG_00214, 8949c0e8541e2f8202cce8fda61f8a2669cb226a}
constexpr Format Oct(std::uint16_t precision) noexcept
{
    return Format{Fmt::kOct, precision};
}

/// @uptrace{SWS_LOG_00215, 349b1091cf40fcc9b437659cee9bf8e69b2b9e2f}
constexpr Format Bin() noexcept
{
    return Format{Fmt::kBin, 65535};
}

/// @uptrace{SWS_LOG_00216, 3fe58b1e64836a328f3f886e32c9bbfe6b57f9ca}
constexpr Format Bin(std::uint16_t precision) noexcept
{
    return Format{Fmt::kBin, precision};
}

/// @uptrace{SWS_LOG_00217, 32809fe6c64eea98ec443dc8b9dbdaa65363c2b7}
constexpr Format DecFloat(std::uint16_t precision = 6) noexcept
{
    return Format{Fmt::kDecFloat, precision};
}

/// @uptrace{SWS_LOG_00218, a2b89199159baa3c9c255f25738055a02f4287e4}
constexpr Format DecFloatMax() noexcept
{
    return Format{Fmt::kDecFloat, 65535};
}

/// @uptrace{SWS_LOG_00219, 8014b9c2221bc818e5b923e4cb3cb593227deac1}
constexpr Format EngFloat(std::uint16_t precision = 6) noexcept
{
    return Format{Fmt::kEngFloat, precision};
}

/// @uptrace{SWS_LOG_00220, 0dfdbcb8b66ff63b38da9b291ac9740bba6da01b}
constexpr Format EngFloatMax() noexcept
{
    return Format{Fmt::kEngFloat, 65535};
}

/// @uptrace{SWS_LOG_00221, e04e59f5fe1eb396aee339695be83346372bd148}
constexpr Format HexFloat(std::uint16_t precision) noexcept
{
    return Format{Fmt::kHexFloat, precision};
}

/// @uptrace{SWS_LOG_00222, a4ec4eb41c6f6b6b17f01f7bdac1d68bc9a88ea8}
constexpr Format HexFloatMax() noexcept
{
    return Format{Fmt::kHexFloat, 65535};
}

/// @uptrace{SWS_LOG_00223, abf8305fcc12dc7aef36508627415959052d66c5}
constexpr Format AutoFloat(std::uint16_t precision = 6) noexcept
{
    return Format{Fmt::kAutoFloat, precision};
}

/// @uptrace{SWS_LOG_00224, a361d659e9b73603e23bd3f3282ee95f24c48ac7}
constexpr Format AutoFloatMax() noexcept
{
    return Format{Fmt::kAutoFloat, 65535};
}

/**
 * @defgroup logstream Log Stream
 * @brief Stream based message handler.
 */

/**
 * @ingroup logstream
 * @class LogStream
 *
 * @brief Class representing a log message.
 *
 * Insert stream operators are to be used for appending data.
 *
 * @note Normally, you would not use this class directly, but use one of the log methods provided in
 * the main logging API or an instance of the Logger class instead. Those methods automatically setup
 * an object of this class with the given log severity level. The only reason to get in touch with this
 * class directly is if you want to hold a @c LogStream object longer than the default one-statement scope.
 * This is useful in order to create log messages that are distributed over multiple code lines.
 * See @c Flush() method for further information.
 *
 * Every call on the insert stream operator against this object will be processed as a call to the
 * underlying DLT back-end, which means that the message buffer is going to be filled with payload data.
 *
 * Once this object gets out of scope (in normal usage as soon as the statement ends), its @c dtor is
 * calling the message flush command on the DLT back-end which marks the message buffer as ready to be
 * sent out remotely.
 *
 * @c LogStream supports all of the primitive data types (PoDs) natively. However, it can be easily extended
 * for your own complex types by providing a stream operator that makes use of already supported types.
 *
 * @code
 * struct MyCustomType {
 *   int8_t foo;
 *   std::string bar;
 * };
 *
 * LogStream& operator<<(LogStream& out, const MyCustomType& value) {
 *     return (out << value.foo << value.bar);
 * }
 *
 * g_loggerCtx0.LogDebug() << MyCustomType{42, "The answer is"};
 * @endcode
 */

class Logger;  // forward declare Logger class

/**
 * Helper struct that is utilized as custom type.
 * Holds an integer value that will be logged with a special format.
 * @uptrace{SWS_LOG_00108, fb410a8700342bc85e3ed03fba96b75defbcd13f}
 */
struct LogHex8
{
    uint8_t value;
};
/**
 * @uptrace{SWS_LOG_00109, f4f35c5edb369745ebd987fd985854eac6389b4e}
 */
struct LogHex16
{
    uint16_t value;
};
/**
 * @uptrace{SWS_LOG_00110, c4439cdfd1e353c378aec2c77469ae78ab5f7573}
 */
struct LogHex32
{
    uint32_t value;
};
/**
 * @uptrace{SWS_LOG_00111, 86a5ca07138728f3d2d7d37bc6652240a7d19250}
 */
struct LogHex64
{
    uint64_t value;
};
/**
 * @uptrace{SWS_LOG_00112, 45ea56e207d30f32e898283bdf732330a6952a58}
 */
struct LogBin8
{
    uint8_t value;
};
/**
 * @uptrace{SWS_LOG_00113, 3c6472b96479d0569e66f8b086eac61f81fd676e}
 */
struct LogBin16
{
    uint16_t value;
};
/**
 * @uptrace{SWS_LOG_00114, 5583de543031474b3eedfbd28b065d54732de646}
 */
struct LogBin32
{
    uint32_t value;
};
/**
 * @uptrace{SWS_LOG_00115, bb8ae642d36ab1769fa2311d1a6ea9671c7e8a12}
 */
struct LogBin64
{
    uint64_t value;
};

template <typename T>
struct Argument
{
    const T& value;
    const char* const name;
    const char* const unit;
    Format fmt;
};

class LogStream final
{
public:
    LogStream() = delete;

    /**
     * @brief Creates the message stream object.
     *
     * Initiates it with the given log level directly on the back-end.
     *
     * @param[in] logLevel  The severity level of this message
     * @param[in] logger    The associated logger context
     */
    LogStream(LogLevel logLevel, const Logger& logger) noexcept;

    /**
     * @brief Flushes the log message before destroying the stream object.
     *
     * Unless it was not explicitly flushed before, by calling @c Flush().
     */
    ~LogStream();

    /*
     * The big five.
     *
     * We actually don't want this class movable or copyable, but enforce RVO instead.
     * Since "Guaranteed copy elision" will be supported up from C++17, declaring the move ctor
     * without definition is a workaround and is necessary because we have a custom dtor.
     * With the missing move ctor implementation, explicit calls of std::move() on objects
     * of this class, will be prevented by a compile error.
     */
    LogStream(const LogStream&) = delete;
    LogStream& operator=(const LogStream&) = delete;
    LogStream(LogStream&&);
    LogStream& operator=(LogStream&&) = delete;

    /**
     * @brief Processes the current log buffer.
     *
     * And prepares the object for new message in one go. Further usage of the @c LogStream object
     * after calling this method will end up in a new message. Use this method in case you want to
     * build your message distributed over multiple code lines.
     *
     * @code
     * LogStream logInfoBuilder{g_loggerCtx0.LogInfo()};
     * logInfoBuilder << "message builder...";
     *
     * logInfoBuilder << 123;
     * logInfoBuilder << "one more param.";
     * logInfoBuilder << 4.56;
     * logInfoBuilder << "we're done...";
     * logInfoBuilder.Flush(); // sends out what is in the buffer as one single message
     *
     * logInfoBuilder << "new message initiated...";
     * @endcode
     *
     * @note Calling @c Flush() is only necessary if the @c LogStream object is going to be re-used within
     * the same scope. Otherwise, if the object goes out of scope (e.g. end of function block), than
     * flush operation will be anyway done internally by the @c dtor.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00039, 204b5ed159195a8f08932264562883f670d289d8}
     */
    void Flush() noexcept;

    /// @name DLT primitive types
    /// Build-in support for DLT native types.
    /// @{
    /**
     * @brief Writes boolean parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00040, 7e5ca292fd7ca4b1c62d8f2a1807edf48c57f595}
     */
    LogStream& operator<<(bool value) noexcept;
    /**
     * @brief Writes unsigned int 8 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00041, 7f434994eaa6d7ecd4fc6fb747372673c2ddeb66}
     */
    LogStream& operator<<(uint8_t value) noexcept;
    /**
     * @brief Writes unsigned int 16 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00042, 091a049ce440bb8cbdb186d7aad4236417a14cd7}
     */
    LogStream& operator<<(uint16_t value) noexcept;
    /**
     * @brief Writes unsigned int 32 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00043, a05317d9a49d86eb74ef77a639258c82f83403e7}
     */
    LogStream& operator<<(uint32_t value) noexcept;
    /**
     * @brief Writes unsigned int 64 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00044, eff65bb95853281085f44e277307eb9d3c96c27b}
     */
    LogStream& operator<<(uint64_t value) noexcept;
    /**
     * @brief Writes signed int 8 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00045, 0e01ac41f6c2ee5ae36cda54cbc9cf9185846754}
     */
    LogStream& operator<<(int8_t value) noexcept;
    /**
     * @brief Writes signed int 16 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00046, 2586a6153cc55a079e0ffd10f281b32d5eaba7c4}
     */
    LogStream& operator<<(int16_t value) noexcept;
    /**
     * @brief Writes signed int 32 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00047, 68db8478121317c797a470d9200c92d786632f7e}
     */
    LogStream& operator<<(int32_t value) noexcept;
    /**
     * @brief Writes signed int 64 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00048, 5ca8ba5c598c963594797663cde8baeaab5608e7}
     */
    LogStream& operator<<(int64_t value) noexcept;
    /**
     * @brief Writes float 32 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00049, 0e153d029d80d3d68648dd21f53608d200d854ef}
     */
    LogStream& operator<<(float value) noexcept;
    /**
     * @brief Writes float 64 bit parameter into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00050, 1675a097ec25711a54f2534e30b70fc4bd9db3cc}
     */
    LogStream& operator<<(double value) noexcept;
    /// @}

    /// @name DLT special types
    /// Build-in support for DLT special format types.
    /// @{

    /**
     * @brief Writes unsigned int parameter into message, formatted as hexadecimal 8 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00053, 4eff54bb1c4b76ed7305f339207dd95d77b6241c}
     */
    LogStream& operator<<(const LogHex8& value) noexcept;

    /**
     * @brief Writes unsigned int parameter into message, formatted as hexadecimal 16 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00054, ad7ac021bbe7bb139eacae5843fd4aa0388f837e}
     */
    LogStream& operator<<(const LogHex16& value) noexcept;

    /**
     * @brief Writes unsigned int parameter into message, formatted as hexadecimal 32 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00055, dc9396ae3afae043923d5db60992666ab5c27fdc}
     */
    LogStream& operator<<(const LogHex32& value) noexcept;

    /**
     * @brief Writes unsigned int parameter into message, formatted as hexadecimal 64 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00056, d729c4f9a31565851f1cc6d9da4c5c1b41f6f3bb}
     */
    LogStream& operator<<(const LogHex64& value) noexcept;

    /**
     * @brief Writes unsigned int parameter into message, formatted as binary 8 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00057, 1c1f2cc9e7f1acfb6f9db0b3d896bc2aa665b91b}
     */
    LogStream& operator<<(const LogBin8& value) noexcept;

    /**
     *  @brief Writes unsigned int parameter into message, formatted as binary 16 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00058, 6b5b2636b868b25e07b83a2722f222dd01eaa763}
     */
    LogStream& operator<<(const LogBin16& value) noexcept;

    /**
     *  @brief Writes unsigned int parameter into message, formatted as binary 32 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00059, 49fce8e5bc863b4640d3a1095c7386938e396f16}
     */
    LogStream& operator<<(const LogBin32& value) noexcept;

    /**
     *  @brief Writes unsigned int parameter into message, formatted as binary 64 digits.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00060, 3628b35904da885df2f444178c4b1fb798fea412}
     */
    LogStream& operator<<(const LogBin64& value) noexcept;

    /**
     *  @brief Writes ara::core::StringView into message.
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00062, 48934b5701627ad4631115592a50e080a172871d}
     */
    LogStream& operator<<(const ara::core::StringView value) noexcept;

    /**
     *  @brief Writes null terminated UTF8 string into message. (NOT sPECIFIED. WILL BE REMOVED IN FUTURE!)
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00051, 971001fa7e4c8f06f0c765623a7ee34f8f8554d6}
     */
    LogStream& operator<<(const char* const value) noexcept;

    /**
     * @brief Add source file location into the message
     *
     * This function has no effect if another member function that adds
     * content to the current message has already been called.
     *
     * @param file the source file identifier
     * @param line the source file line number
     * @returns *this
     *
     * @uptrace{SWS_LOG_00129, 83ee46836cb1dab00727dc894b69e8ab046bab16}
     */
    LogStream& WithLocation(ara::core::StringView file, int line) noexcept;

    /**
     * @brief Add privacy level into the message
     *
     * As our underlying protocol is still DLTv1, which does not support privacy flags,
     * we simply ignore the argument.
     *
     * @uptrace{SWS_LOG_00258, a796b410a5629211c9b4a4f54c8b65e31c327e3d}
     */
    template <typename T>
    LogStream& WithPrivacy(T value) noexcept
    {
        static_assert(std::is_enum<T>::value || std::is_integral<T>::value, "must be enum or integral type");
        static_cast<void>(value);
        return *this;
    }

    /// @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
    /// @uptrace{SWS_LOG_00124, 0d8a63d0ab888d07f74a7ad55e037063cefa9e05}
    friend LogStream& operator<<(LogStream& out, const ara::core::ErrorCode& value) noexcept;

    /**
     * @brief Write a byte sequence into message
     *
     * This call shall copy the sequence of core::Byte objects as-is into the message.
     *
     * When output to the console, this byte sequence shall be shown
     * as a sequence of apostrophe-separated list of hexadecimal octet-pairs,
     * for instance: "48'65'6c'6c'6f"
     *
     * @param data a Span<const Byte> covering the range to be logged
     * @returns *this
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00128, 6dc35055a3a8ff91d56700bf4923352125a2b64b}
     */
    LogStream& operator<<(ara::core::Span<const ara::core::Byte> data) noexcept;
    /// @}

    /**
     * @brief Writes an argument with attributes into the message
     *
     * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
     * @uptrace{SWS_LOG_00203, 7907470c7cbf09b4e99754feb1b97585189bcd5e}
     */
    template <typename T>
    LogStream& operator<<(const Argument<T>& arg) noexcept
    {
        if (isInitialized()) {
            putValue(arg.value, arg.name, arg.unit, arg.fmt);
        }
        return *this;
    }

private:
    bool isInitialized() const noexcept;
    std::size_t getBufSize() const noexcept;

    void putValue(bool value, const char* name, const char* /*ignore*/, Format const& fmt) noexcept;
    void putValue(uint8_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(uint16_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(uint32_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(uint64_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(int8_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(int16_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(int32_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(int64_t value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(float value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(double value, const char* name, const char* unit, Format const& fmt) noexcept;
    void putValue(const ara::core::StringView& value,
        const char* name,
        const char* /*ignore*/,
        Format const& fmt) noexcept;
    void putValue(const char* value, const char* name, const char* /*ignore*/, Format const& fmt) noexcept;
    void putValue(const ara::core::Span<const ara::core::Byte>& value,
        const char* name,
        const char* /*ignore*/,
        Format const& fmt) noexcept;

    internal::LogReturnValue logRet_{internal::LogReturnValue::kReturnOk};
    void* logLocalData_;
};

// Support for LogStream objects as rvalue reference. Enables custom type <<operator overload as first call
template <typename T>
LogStream& operator<<(LogStream&& out, T&& value) noexcept
{
    return (out << std::forward<T>(value));
}

// Support for signed long long (transforms into int64_t on 64 bit platforms)
template <typename T = void,
    typename std::enable_if<((!std::is_same<long long, int64_t>::value) && (sizeof(long long) == sizeof(int64_t))),
        T>::type* = nullptr>
inline LogStream& operator<<(LogStream& out, long long value) noexcept
{
    return (out << static_cast<int64_t>(value));
}

// Support for signed long (transforms into int32_t on 32 bit platforms)
template <typename T = void,
    typename std::enable_if<((!std::is_same<long, int32_t>::value) && (sizeof(long) == sizeof(int32_t))),
        T>::type* = nullptr>
inline LogStream& operator<<(LogStream& out, long value) noexcept
{
    return (out << static_cast<int32_t>(value));
}

// Support for unsigned long long (transforms into uint64_t on 64 bit platforms)
template <typename T = void,
    typename std::enable_if<((!std::is_same<unsigned long long, uint64_t>::value)
                                && (sizeof(unsigned long long) == sizeof(uint64_t))),
        T>::type* = nullptr>
inline LogStream& operator<<(LogStream& out, unsigned long long value) noexcept
{
    return (out << static_cast<uint64_t>(value));
}

// Support for unsigned long (transforms into uint32_t on 32 bit platforms)
template <typename T = void,
    typename std::enable_if<((!std::is_same<unsigned long, uint32_t>::value)
                                && (sizeof(unsigned long) == sizeof(uint32_t))),
        T>::type* = nullptr>
inline LogStream& operator<<(LogStream& out, unsigned long value) noexcept
{
    return (out << static_cast<uint32_t>(value));
}

/// @brief Writes LogLevel enum parameter as text into message.
///
/// @uptrace{SWS_LOG_00063, 0d269bea647bf5d180398c3761ac26a315d56844}
LogStream& operator<<(LogStream& out, LogLevel value) noexcept;

constexpr LogHex32 loghex(uint32_t val) noexcept
{
    return LogHex32{val};
}
constexpr LogHex64 loghex(uint64_t val) noexcept
{
    return LogHex64{val};
}

/// @brief Writes pointer address into message, formatted as hexadecimal.
inline LogStream& operator<<(LogStream& out, const void* const value) noexcept
{
    return (out << loghex(reinterpret_cast<std::uintptr_t>(value)));
}

/// @brief Writes std::string into message.
inline LogStream& operator<<(LogStream& out, const std::string& value) noexcept
{
    return (out << value.c_str());
}

/// @uptrace{SWS_LOG_00125, 454da5f9fe20575f64002c1b5a8a40b8f6984348}
template <typename Rep, typename Period>
inline LogStream& operator<<(LogStream& out, const std::chrono::duration<Rep, Period>& value) noexcept
{
    auto getUnit = []() -> std::string {
        if (std::is_same<typename Period::type, std::nano>::value)
            return "ns";
        if (std::is_same<typename Period::type, std::micro>::value)
            return "us";
        if (std::is_same<typename Period::type, std::milli>::value)
            return "ms";
        if (std::is_same<typename Period::type, std::ratio<1>>::value)
            return "s";
        if (std::is_same<typename Period::type, std::centi>::value)
            return "cs";
        if (std::is_same<typename Period::type, std::deci>::value)
            return "ds";

        std::ostringstream otherUnit;
        otherUnit << "(" << Period::num << "/" << Period::den << ")s";
        return otherUnit.str();
    };

    std::ostringstream s;
    s << std::fixed;
    s << value.count() << getUnit();

    return out << s.str();
}

/**
 * @brief Write a core::InstanceSpecifier into the message
 *
 * The InstanceSpecifier shall be shown as the result of calling InstanceSpecifier::ToString.
 *
 * @param out the LogStream object into which to add the value
 * @param value the InstanceSpecifier to log
 * @returns out
 *
 * @uptrace{SWS_LOG_00002, 9664bc28e7ea1c9a1af220ece565e32c19577919}
 * @uptrace{SWS_LOG_00126, 49a93fedf5f5fa6f79c43bfc87cc26f564435a79}
 */
LogStream& operator<<(LogStream& out, const ara::core::InstanceSpecifier& value) noexcept;
/// @}

}  // namespace log
}  // namespace ara

#endif  // APD_ARA_LOG_LOG_STREAM_H_
