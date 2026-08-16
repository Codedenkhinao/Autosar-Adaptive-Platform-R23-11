#include <stdint.h>
#include <thread>
#include <chrono>
#include <signal.h>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <atomic>
#include <iostream>
#include <sys/stat.h>
#include <sys/types.h>

#include <ara/core/initialization.h>
#include <ara/exec/execution_client.h>
#include <ara/log/logger.h>
#include <ara/phm/supervised_entity.h>

#include <ara/phm/supervised_entities/phmseinterface_cyclic/PhmSEInterface_Cyclic.h>

using namespace ara::log;
using namespace ara::phm::supervised_entities::phmseinterface_cyclic;

void SigTermHandler(int sig);
bool RegisterSigTermHandler(void);

std::atomic_bool termRequested{false};

void SigTermHandler(int sig)
{
    if (sig == SIGTERM) {
        termRequested = true;
    }
}
bool RegisterSigTermHandler(void)
{
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        return false;
    }
    return true;
}

int main(int argc, char *argv[])
{
    bool triggerIncorrectCP = false;
    (void) argc;
    (void) argv;

    if (!ara::core::Initialize())
    {
        return EXIT_FAILURE;
    }
    RegisterSigTermHandler();

    auto& logger = CreateLogger("SPSA", "...", ara::log::LogLevel::kVerbose);

    ara::core::InstanceSpecifier seInstSpecifier{R_SupervisedInterface_0};
    ara::phm::SupervisedEntity<Checkpoints> se(seInstSpecifier);

    ara::exec::ExecutionClient exec_client;
    exec_client.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    logger.LogInfo() << "Sample Supervised Application: in kRunning state";

    se.ReportCheckpoint(Checkpoints::PhmCheckpoint_Cyclic_100ms);

    while (!termRequested)
    {
        // TBD: receive signal to create incorrect reported checkpoint.
        if (!triggerIncorrectCP)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        else
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        se.ReportCheckpoint(Checkpoints::PhmCheckpoint_Cyclic_100ms);
    }

    logger.LogInfo() << "Sample Supervised Application: about terminated";

    if (!ara::core::Deinitialize())
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}