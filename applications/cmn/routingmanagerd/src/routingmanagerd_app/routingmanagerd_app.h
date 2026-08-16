#ifndef ROUTINGMANAGERD_APP_H_
#define ROUTINGMANAGERD_APP_H_

#include <atomic>
#include <signal.h>
#include <thread>

#include <ara/exec/execution_client.h>
#include <ara/core/initialization.h>

#include <vsomeip/vsomeip.hpp>
// #include "vsomeip_types.h"
// #include "vsomeip_common.h"

class RoutingManagerdApp
{
public:
    RoutingManagerdApp()
        : runtime_(::vsomeip::runtime::get())
    {}

    /// @brief A method represents the lifecycle of adaptive application.
    /// Shall be called from main() function (return app.Execute())
    ///
    /// @return Execution status
    ///(could be used as a return value from main() function)
    int Execute();

private:
    /// @brief Performs at initialize step actions.
    ///
    /// @return Initialize success status (Was it successful or not)
    bool Initialize();

    /// @brief A method to be executed at runtime.
    bool Run();
        
    /// @brief Performs actions that are required during app termination
    bool Terminate();

    /// @brief Report to Execution Manager that the App reached its running state
    void ReportRunningState();

    /// @brief Loop to keep providing the service until SIGTERM signal is received
    void WaitUntilTermination();

    /// @brief SIGTERM signal handler
    /// This function is used to handle SIGTERM signals.
    ///
    /// @param sig the signal, which is sent to application
    static void SigTermHandler(int sig);

    /// @brief An atomic<bool> flag, which is used for exiting after SIGTERM caught
    static std::atomic_bool _exit_requested;

    std::shared_ptr<::vsomeip::runtime> runtime_;  ///< Interface to the vsomeipd runtime interface
    std::shared_ptr<::vsomeip::application> application_;  ///< Interface to the vsomeipd application interface
};

#endif  // ROUTINGMANAGERD_APP_H_