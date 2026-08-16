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

#include "0x19_read_dtc_information_config.h"

#include <algorithm>
#include <iterator>
#include <string>
#include "boost/property_tree/ptree.hpp"
#include "ara/core/map.h"

namespace
{
// all categories that shall be supported according to Chapter 7.3.1.5.6.
// "ReadDTCInformation" of SWS Diagnostics. Uptraces are not added as that
// could lead to confusion regarding validity of SWS items as only 0x02
// and 0x04 will be supported as of AP-5001/AP-7153
const ara::core::Map<ara::core::String, uint8_t> kCategoryToSubfunctionByte{
    {"REPORT_NUMBER_OF_DTC_BY_STATUS_MASK", 0x01},  // Mnemonic: RNODTCBSM
    {"REPORT_DTC_BY_STATUS_MASK", 0x02},  // Mnemonic: RDTCBSM
    {"REPORT_DTC_SNAPSHOT_RECORD_BY_DTC_NUMBER", 0x04},  // Mnemonic: RDTCSSBDTC
    {"REPORT_DTC_EXT_DATA_RECORD_BY_DTC_NUMBER", 0x06},
    {"REPORT_NUMBER_OF_DTC_BY_SEVERITY_MASK_RECORD", 0x07},
    {"REPORT_DTC_FAULT_DETECTION_COUNTER", 0x14},
    {"REPORT_USER_DEF_MEMORY_DTC_BY_STATUS_MASK", 0x17},
    {"REPORT_USER_DEF_MEMORY_DTC_SNAPSHOT_RECORD_BY_DTC_NUMBER", 0x18},
    {"REPORT_USER_DEF_MEMORY_DTC_EXT_DATA_RECORD_BY_DTC_NUMBER", 0x19}};
}  // namespace

namespace ara
{
namespace diag
{
namespace dem
{
namespace service
{

ReadDTCInformationConfiguration::ReadDTCInformationConfiguration(const boost::property_tree::ptree& config)
    : m_logger{ara::log::CreateLogger("RDIC", "ReadDTCInformation Configuration Context")}
{
    ParseCategoriesForSupportedSubfunctions(config);
}

bool ReadDTCInformationConfiguration::IsSubfunctionSupported(const uint8_t udsReportType) const noexcept
{
    auto found = std::find(m_supportedSubfunctions.begin(), m_supportedSubfunctions.end(), udsReportType);
    if (found != std::end(m_supportedSubfunctions)) {
        return true;
    }

    return false;
}

void ReadDTCInformationConfiguration::ParseCategoriesForSupportedSubfunctions(const boost::property_tree::ptree& config)
{
    const auto& categories = config.get_child_optional("categories");
    if (!categories || (*categories).size() == 0) {
        m_logger.LogInfo() << "No ReadDTC categories set. No subfunctions are supported! Consider adapting the DEXT.";
    } else {
        for (const auto& each : categories.get()) {
            const auto& category = each.second.get<std::string>("category");

            const auto& found = kCategoryToSubfunctionByte.find(category.c_str());
            if (found != kCategoryToSubfunctionByte.end()) {
                m_supportedSubfunctions.push_back(found->second);
            }
        }
    }
}

}  // namespace service
}  // namespace dem
}  // namespace diag
}  // namespace ara
