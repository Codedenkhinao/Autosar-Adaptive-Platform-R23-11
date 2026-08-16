#include "ara/core/initialization.h"
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"

#include "ara/per/key_value_storage.h"
#include "ara/per/per_error_domain.h"

#include "ara/core/instance_specifier.h"
#include <iostream>

using namespace ara::per;

constexpr auto kDatabasePerPort = "sample_per_exe/root_swc/sample_per_RPPort";

// KEEP -> always write config initial value
// UPDATE -> not existed key -> write config initial value

static void ReadWriteToKvsStore(ara::log::Logger& logger)
{
    logger.LogInfo() << "____1 KEY VALUE STORAGE WRITE DEMO STARTS";
    auto result = OpenKeyValueStorage(ara::core::InstanceSpecifier(kDatabasePerPort));
    
    if (!result) {
        logger.LogError() << "Failed to create key-value-storage due to: " << result.Error().Message();
        return;
    }
    auto db = std::move(result).Value();

    db->SetValue("hello-key-value-storage", 12345);
    db->SetValue("hello-key-negative-int", -12345);
    db->SetValue("hello-key-float", static_cast<float>(1.234567));
    db->SetValue("hello-key-double", static_cast<double>(1.234567));
    db->SetValue("hello-key-string", ara::core::String("hello-adaptive!"));
    db->SetValue("hello-key-negative-int64", -12345123412341234);
    db->SetValue("hello-key-int64", 12345123412341234);
    db->SetValue("hello-key-bool", bool(true));
    db->SetValue("hello-key-uint64", static_cast<uint64_t>(18446744073709551615UL));
    db->SyncToStorage();
    logger.LogInfo() << "____2 KEY VALUE STORAGE WRITE END";
}

int main()
{
    if (!ara::core::Initialize())
        return EXIT_FAILURE;

    ara::exec::ExecutionClient execClient;
    execClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    auto& logger = ara::log::CreateLogger("PER", "...");
    logger.LogInfo() << "Starting Persistency Demo...";

    ReadWriteToKvsStore(logger);

    if (!ara::core::Deinitialize())
        return EXIT_FAILURE;

    return 0;
}
