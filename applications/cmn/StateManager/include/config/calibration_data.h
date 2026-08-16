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

#ifndef APD_SM_CALIBRATION_DATA_H_
#define APD_SM_CALIBRATION_DATA_H_

#include "ara/core/string.h"
#include "ara/core/string_view.h"
#include "ara/core/vector.h"

namespace apd
{
namespace sm
{
namespace config
{

class CalibrationData final
{
public:
    /// @brief Opens the calibration data, reads it and saves the data in this class.
    explicit CalibrationData(const ara::core::StringView calibrationDataPath);

    /// @uptrace{SWS_SM_00005, 8462717d5bad6ee0470b64a9fd84915a5a59c2c1}
    const ara::core::Vector<ara::core::String>& GetDeactivatedFunctionGroups() const noexcept;

private:
    ara::core::Vector<ara::core::String> deactivatedFunctionGroups_;
};

}  // namespace config
}  // namespace sm
}  // namespace apd

#endif  // APD_SM_CALIBRATION_DATA_H_
