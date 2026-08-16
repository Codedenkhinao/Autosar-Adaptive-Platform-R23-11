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

#ifndef SOURCE_RUNTIME_DM_H_
#define SOURCE_RUNTIME_DM_H_

#include <memory>

#include "boost/property_tree/ptree_fwd.hpp"

#include "common/runtime.h"
#include "common/i_diagnostic_manager_plugin_factory.h"
#include "dcm/diagnostic_communication_manager_interface.h"
#include "dem/diagnostic_event_manager_interface.h"

namespace ara
{
namespace diag
{

/**
 * \brief class which provides the basic runtime environment for dcm and dem.
 */
class RuntimeDM : public ara::diag::Runtime
{
public:
    /**
     * \brief Constructor of RuntimeDM.
     *
     * \param config The config object used by DCM and DEM.
     */
    explicit RuntimeDM(const boost::property_tree::ptree& config);

    /**
     * Delete default copy constructor: References between DCM and DEM would be erroneous.
     */
    RuntimeDM(const RuntimeDM&) = delete;

    /**
     * \brief Creates an instance of the Runtime.
     *
     * Fills the instance_ pointer and installs a signal handler. This method is threadsafe. It is guaranteed that at
     * most one Runtime instance is created, no matter how may times this Function is called in parallel.
     *
     * If instance_ != nullptr, this method does nothing.
     */
    static void MakeInstance();

    /**
     * \brief Return the Runtime instance.
     */
    static RuntimeDM& GetInstance();

    /**
     * read in configuration information and initialize runtime from it.
     */
    void Initialize();

    /**
     * Start services. After this method has been finished successfully, dcm is:
     * - able to serve UDS diag request comming in from protocol adapters.
     * - able to handle handle diag requests initiated from local clients.
     */
    void Run();

    /**
     * stops service handling (incoming and outgoing UDS requests). Method returns
     * as soon as services have been stopped.
     */
    void Shutdown();

    /**
     * Returns the Interface to DCM instance
     */
    dcm::DCMInterface& GetDCMInterface()
    {
        return *dcm_;
    }

    /**
     * Returns the Interface to DEM instance
     */
    dem::DEMInterface& GetDEMInterface()
    {
        return *dem_;
    }

protected:
    /**
     * \brief The plugin factory.
     */
    std::unique_ptr<ara::diag::common::IDiagnosticManagerPluginFactory> plugin_factory_;

    /**
     * \brief The Diagnostic Event Manager.
     */
    std::unique_ptr<ara::diag::dem::DEMInterface> dem_;

    /**
     * \brief The Diagnostic Communication Manager.
     */
    std::unique_ptr<ara::diag::dcm::DCMInterface> dcm_;
};

}  // namespace diag
}  // namespace ara

#endif  // SOURCE_RUNTIME_DM_H_
