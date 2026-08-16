#include <csignal>
#include <thread>
#include "boost/program_options.hpp"

#include "ara/core/string.h"
#include "ara/com/internal/runtime.h"
#include "ara/exec/execution_client.h"
#include "ara/log/logger.h"
#include "ara/log/ifc/logging.h"
#include "ara/core/initialization.h"

#include "find_service.h"
#include "vpackage_management_app.h"

// Additional libraries for the new functions
#include <dirent.h> // Directory operations
#include <cstring>  // String manipulations
#include <unistd.h>

using ara::vucm::proxy::VehiclePackageManagementProxy;
using apd::ucm::ota::VehiclePackageManagementApp;
using namespace std::chrono;

// Checks if directory is empty if empty, no swpkg and no vpkg available
static bool directoryNotEmpty(const char* directory, ara::log::Logger& logger) {
    DIR* dir = opendir(directory);

    // if dir can't be opened
    if (!dir) {
        logger.LogInfo() << "Directory does not exist or can't be opened";
        return false;
    }

    // Checks that directory has contents
    struct dirent* files;
    while ((files = readdir(dir)) != nullptr) {
        if (std::strcmp(files->d_name, ".") != 0 && std::strcmp(files->d_name, "..") != 0) {
            closedir(dir);
            return true;
        }
    }

    // Proceed here if directory is empty
    closedir(dir);
    logger.LogInfo() << "Directory is empty, waiting for packages";
    return false;
}

// Delete the vpkg and swpkg after ota has run its sequence
static bool deletePackages(const char* directory, ara::log::Logger& logger) {
  DIR* dir = opendir(directory);
  if (!dir) {
      logger.LogError() << "Error opening directory: " << strerror(errno);
      return false;
  }

  struct dirent* entry;
  while ((entry = readdir(dir)) != nullptr) {
      // Skip . and ..
      if (std::strcmp(entry->d_name, ".") == 0 || std::strcmp(entry->d_name, "..") == 0) {
          continue;
      }

      std::string filePath = std::string(directory)+ "/" + entry->d_name;
      if (unlink(filePath.c_str()) != 0) {
          logger.LogError() << "Error deleting file " << filePath << ": " << strerror(errno);
          return false;
      } else {
          logger.LogInfo() << "Deleted file: " << filePath;
      }
  }

  closedir(dir);
  return true;
}

static bool TransferVehiclePackage(VehiclePackageManagementApp<VehiclePackageManagementProxy>& app,
    ara::log::Logger& logger,
    ara::core::String const& testDataLocation,
    ara::core::String const& vehiclepackage)
{
    logger.LogInfo() << "Transferring" << testDataLocation + "/" + vehiclepackage;
    return app.TransferVehiclePackage(testDataLocation + "/" + vehiclepackage);
}

static bool TransferSoftwarePackages(VehiclePackageManagementApp<VehiclePackageManagementProxy>& app,
    ara::log::Logger& logger,
    ara::core::String const& testDataLocation)
{
    bool result = true;

    const auto packages = app.GetRequestedPackages();
    for (auto& swPackage : packages) {
        logger.LogInfo() << "Transferring" << testDataLocation + "/" + swPackage.name;
        result &= app.TransferSoftwarePackage(testDataLocation, swPackage.name);
        if (!result)
            break;
    }
    return result;
}

static bool readProgramOptions(int ac,
    char** av,
    ara::core::String& providerMode,
    ara::core::String& testDataLocation,
    ara::core::String& vehiclepackage,
    ara::core::String& configFile,
    ara::log::Logger& logger)
{
    try {
        boost::program_options::options_description desc("Allowed options", 140);
        desc.add_options()
            // general
            ("help", "Show this help and exit")("provider-mode",
                boost::program_options::value<ara::core::String>(&providerMode)->default_value("localProvider"),
                "Provider mode of the ota client")
            // the processing of vehicle/software packages
            ("vehiclepackage",
                boost::program_options::value<ara::core::String>(&vehiclepackage)->default_value("ucm_vpm_simple.arvp"),
                "Name of vehicle package")("datapath",
                boost::program_options::value<ara::core::String>(&testDataLocation)
                    ->default_value("/sysroot/opt/sample_ota_client/var"),
                "Location of vehicle/software packages to be stored")  // location
            ("c",
                boost::program_options::value<ara::core::String>(&configFile),
                "Configuration file")  // provider config-file
            ;

        boost::program_options::variables_map vm;
        boost::program_options::store(boost::program_options::parse_command_line(ac, av, desc), vm);

        // in case help is requested, it is shown and no values are returned
        if (vm.count("help")) {
            std::cout << desc << "\n";
            return false;
        }

        // update values and inform on success
        boost::program_options::notify(vm);
        return true;

    } catch (std::exception& e) {
        logger.LogError() << "Error: " << e.what();
    } catch (...) {
        logger.LogError() << "Exception of unknown type!";
    }

    return false;  // return no values by default
}

// Atomic flag for exit after SIGTERM caught
std::atomic_bool continueExecution{true};

static void SigTermHandler(int signal)
{
    if (signal == SIGTERM) {
        // set atomic exit flag
        continueExecution = false;
    }
}

static bool RegisterSigTermHandler()
{
    struct sigaction sa;
    sa.sa_handler = SigTermHandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    // register signal handler
    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        // Could not register a SIGTERM signal handler
        return false;
    }
    return true;
}

static void RunLocalProvider(ara::log::Logger& logger,
    VehiclePackageManagementApp<VehiclePackageManagementProxy>& app,
    ara::core::String const& testDataLocation,
    ara::core::String const& vehiclepackage)
{
    bool result = true;
    std::unique_lock<std::mutex> lock(app.campaignMutex_);
    logger.LogInfo() << "Running local OTA Client provider";
    using namespace std::chrono;
    
    bool is_callTransfer = false;
    while (continueExecution) {
        if (directoryNotEmpty(testDataLocation.c_str(), logger)) {
            is_callTransfer = true;
            logger.LogDebug() << "call TransferVehiclePackage";
            result = TransferVehiclePackage(app, logger, testDataLocation, vehiclepackage);
            logger.LogDebug() << "call TransferVehiclesPackages Done";

            logger.LogDebug() << "call TransferSoftwarePackages";
            result &= TransferSoftwarePackages(app, logger, testDataLocation);
            logger.LogDebug() << "call TransferSoftwarePackages Done";
        }

        if (result && is_callTransfer) {
            logger.LogDebug() << "Delete transfer directory";
            deletePackages(testDataLocation.c_str(), logger);
            
            // reset all flags  
            result = false;
            is_callTransfer = false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}

static void RunProvider(ara::log::Logger& logger,
    ara::core::String const& providerMode,
    VehiclePackageManagementApp<VehiclePackageManagementProxy>& app,
    ara::core::String const& testDataLocation,
    ara::core::String const& vehiclepackage)
{
    logger.LogInfo() << "Starting provider:" << providerMode;
    if (providerMode == "localProvider")
        RunLocalProvider(logger, app, testDataLocation, vehiclepackage);
    else
        logger.LogInfo() << "Invalid run mode!";
}

int main(int ac, char** av)
{
    std::cout << "OTA SAMPLES DEMO STARTS" << std::endl;
    std::cout << "===========================" << std::endl;

    if (!ara::core::Initialize())
        return EXIT_FAILURE;

    // report application state
    ara::exec::ExecutionClient execClient;
    execClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);

    auto& logger = ara::log::CreateLogger("MAIN", "OTA main context");
    logger.LogInfo() << "Starting OTA Sample Application";

    if (!RegisterSigTermHandler())
        logger.LogError() << "Unable to register signal handler";

    ara::core::String testDataLocation;
    ara::core::String vehiclepackage;
    ara::core::String configFile;
    ara::core::String providerMode;

    std::shared_ptr<VehiclePackageManagementProxy> service;
    std::shared_ptr<VehiclePackageManagementApp<VehiclePackageManagementProxy>> app;
    auto foundService = apd::ucm::ota::FindVehiclePackageManagementService();

    if (readProgramOptions(ac, av, providerMode, testDataLocation, vehiclepackage, configFile, logger)) {
        if (foundService.has_value()) {
            service = *foundService;
            app = std::make_unique<VehiclePackageManagementApp<VehiclePackageManagementProxy>>(service);

            if (app->UpdateStatus() && app->UpdateRequestedPackage()) {
                logger.LogInfo() << "Created Vehicle PackageManagementApp";
                RunProvider(logger, providerMode, *app, testDataLocation, vehiclepackage);
            }
        }
    }

    logger.LogInfo() << "Terminating OTA Sample app.";

    if (!ara::core::Deinitialize())
        return EXIT_FAILURE;

    return 0;
}
