#include <ara/log/logger.h>

#include "routingmanagerd_app.h"

static ara::log::Logger& GetLogger()
{
    static auto& logger = ara::log::CreateLogger("RMGR", "Routing Managerd App");
    return logger;
}

// Atomic flag for exit after SIGTERM caught, ctor is constexpr
std::atomic_bool RoutingManagerdApp::_exit_requested(false);

int RoutingManagerdApp::Execute()
{
    if (Initialize()) {
        if (Run()) {
            if (Terminate()) {
                GetLogger().LogInfo() << "application terminated successfully";
                return EXIT_SUCCESS;
            }
        }
    }

    GetLogger().LogError() << "application failed to execute";
    return EXIT_FAILURE;
}

bool RoutingManagerdApp::Initialize()
{
    if (!ara::core::Initialize())
        return false;
        
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        GetLogger().LogError() << "execution stopped. Unable to register signal handler";
        return false;
    }

    return true;
}

bool RoutingManagerdApp::Run()
{
    ReportRunningState();

    std::thread routingmanagerd_process_thread([&]() {
        // initialize routingmanagerd
        application_ = runtime_->create_application("routingmanagerd");
        if (!application_->init()) {
            GetLogger().LogError() << "execution stopped. Unable to initialize routingmanagerd";
            return;
        }

        // starting routingmanagerd
        GetLogger().LogInfo() << "starting routingmanagerd";
        application_->start();
    });

    WaitUntilTermination();

    // stoping routingmanagerd
    application_->stop();

    routingmanagerd_process_thread.join();

    return true;
}

void RoutingManagerdApp::ReportRunningState()
{
    // report that execution state is running state
    ara::exec::ExecutionClient exec_client;
    if (!exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning).HasValue()) {
        GetLogger().LogError() <<  "failed to report ExecutionState::kRunning";
        return;
    }

    GetLogger().LogInfo() << "reported ExecutionState::kRunning";
}

void RoutingManagerdApp::WaitUntilTermination()
{
    while (!_exit_requested) {
        GetLogger().LogInfo() << "[routingmanagerd] still running ...";
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
}

bool RoutingManagerdApp::Terminate()
{
    if (!ara::core::Deinitialize())
        return false;

    GetLogger().LogInfo() << "terminating";
    return true;
}

void RoutingManagerdApp::SigTermHandler(int sig)
{
    // set atomic exit flag
    _exit_requested = (sig == SIGTERM);
}