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

#ifndef ARA_UCM_VPKGMGR_SWPKG_STEP_H_
#define ARA_UCM_VPKGMGR_SWPKG_STEP_H_

#include "ara/core/vector.h"
#include "activation_step.h"
#include "process_step.h"
#include "transfer_step.h"
#include "boost/variant.hpp"
#include "boost/property_tree/ptree.hpp"

namespace ara
{
namespace log
{
class Logger;
}
namespace vucm
{
namespace vpkgmgr
{

class SwpStep
{
public:
    explicit SwpStep(const boost::property_tree::ptree& SwpStepTree);

    /// @param swpStepCount_ count the number of Software Package step initialized, mostly for testing
    static thread_local int32_t swpStepCount_;

    /// ptree representing this Software Package Step
    boost::property_tree::ptree swpStepTree_;

    /// heterogeneous container containing the various Action Steps
    /// use boost::variant since std::variant is only available from C++17
    /// TODO: test if ara::core::Variant would work instead => seems not available yet
    std::vector<boost::variant<ActivationStep, ProcessStep, TransferStep>> actionStepVector_;
    /// name of this Software Package Step
    ara::core::String swpStepName_;

private:
    log::Logger& log_ = ara::log::CreateLogger("SWPS", "SoftwarePackage Step", ara::log::LogLevel::kVerbose);
};

}  // namespace vpkgmgr
}  // namespace vucm
}  // namespace ara

#endif  // ARA_UCM_VPKGMGR_SWPKG_STEP_H_
