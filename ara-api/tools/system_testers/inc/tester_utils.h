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
 * \brief   Implementation of utility functions
 * \note    Project: Adaptive Platform Test Applications
 * \ingroup System_Test
 */

#ifndef INC_TESTERUTILS_H_
#define INC_TESTERUTILS_H_

#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#if WITH_PRINTS
/** Simple print macro which adds file and line information */
#    define T_UTILS_PRINT(x) std::cout << "[" << __FILE__ << "-" << __LINE__ << "] " << x << std::endl;
#else
/** Disabled print macro */
#    define T_UTILS_PRINT(x)
#endif

namespace APD
{
namespace SYSTEMTEST
{
namespace UTILS
{

/** Convert byte array to 4-byte int.
 *
 * \param[in]         byteArray         byte array to be converted.
 *
 * \return            4-byte int which results from the conversion.
 */
inline uint32_t byteArrayToUint32(const std::vector<uint8_t>& byteArray)
{
    uint32_t retVal = 0u;

    if (4 == byteArray.size()) {
        retVal = static_cast<uint32_t>(byteArray[0]) + (static_cast<uint32_t>(byteArray[1]) << 8)
            + (static_cast<uint32_t>(byteArray[2]) << 16) + (static_cast<uint32_t>(byteArray[3]) << 24);
    } else {
        T_UTILS_PRINT("Byte array has wrong size: " << byteArray.size());
    }

    return retVal;
}

/** Convert 4-byte int to byte array.
 *
 * \param[in]         val             4-byte int to be converted.
 *
 * \return            byte array which results from the conversion.
 */
inline std::vector<uint8_t> uint32ToByteArray(uint32_t val)
{
    std::vector<uint8_t> byteArray;

    for (uint8_t i = 0; i < 4; i++) {
        byteArray.push_back(static_cast<uint8_t>((val >> (i * 8)) & 0xffu));
    }

    return byteArray;
}

/** Convert byte array to float.
 *
 * \param[in]         byteArray         byte array to be converted.
 *
 * \return            float which results from the conversion.
 */
inline float byteArrayToFloat(const std::vector<uint8_t>& byteArray)
{
    /* We assume that float is 4 bytes in size. */
    float retVal = 0.0f;
    uint32_t bits = byteArrayToUint32(byteArray);

    memcpy(&retVal, &bits, sizeof(float));

    return retVal;
}

/** Convert float to byte array.
 *
 * \param[in]         val             float to be converted.
 *
 * \return            byte array which results from the conversion.
 */
inline std::vector<uint8_t> floatToByteArray(float val)
{
    std::vector<uint8_t> byteArray;
    uint32_t bits;

    memcpy(&bits, &val, sizeof(uint32_t));
    byteArray = uint32ToByteArray(bits);

    return byteArray;
}

/** Convert string to byte array.
 *
 * \param[in]         str             string to be converted.
 *
 * \return            byte array which results from the conversion.
 */
inline std::vector<uint8_t> stringToByteArray(const std::string& str)
{
    std::vector<uint8_t> byteArray;

    for (uint8_t i = 0; i < str.size(); i++) {
        byteArray.push_back(static_cast<uint8_t>(str.at(i)));
    }

    return byteArray;
}

/** Convert byte array to string.
 *
 * \param[in]         byteArray       byte array to be converted.
 *
 * \return            string which results from the conversion.
 */
inline std::string byteArrayToString(const std::vector<uint8_t>& byteArray)
{
    std::string str;

    for (uint8_t i = 0; i < byteArray.size(); i++) {
        str.push_back(static_cast<char>(byteArray.at(i)));
    }

    return str;
}

inline auto execCommand(const std::string& cmd)
{
    const char* c_cmd = cmd.c_str();
    T_UTILS_PRINT("Command: " + cmd);
    auto rc = system(c_cmd);

    if (WIFEXITED(rc)) {
        rc = WEXITSTATUS(rc);
    } else {
        rc = -1;
    }
    return rc;
}

} /* namespace UTILS */
} /* namespace SYSTEMTEST */
} /* namespace APD */

#endif /* INC_TESTERUTILS_H_ */
