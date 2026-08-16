Configuration and Extensibility {#configuration_and_extensibility}
==================================================================
[TOC]

The Adaptive Autosar Diagnostic Manager is the equivalent of the Diagnostic Stack in Classic Autosar (DCM & DEM).
The DM currently consists of two parts: The *Core* that implements network communication and UDS and the *Plugins* that implements services whose service interfaces require some customization like DataIdentifier and RoutineService.

A basic implementation of the DEM is also currently available.

In the following, we will give a brief description how to configure and extend the Diagnostic Manager.
We will first focus on how to use and configure the functionality provided by the DM Core before showing how to extend the Core functionality with additional plugins.
Finally, we will give a brief overview on how to extend the network communication capabilities of the Diagnostic Manager, i.e., how to implement new diagnostic protocols.

# DM Configuration {#configuration}

The DCM part of the Diagnostic Manager is configured through the file `etc/dm_config.json`.
The configuration file contains three sections: `Network`, `Conversation`, and `ServiceProcessors`.

### Section "Network"

The `Network` section contains the socket configuration for the DoIP Protocol Handler.
`local_ip` sets the listen address for both the TCP and UDP sockets.
`UdpPort` sets the port to use for UDP communication and `TcpPort` sets the listen port for new TCP connections.
Both port values are given as decimal numbers.

### Section "Conversation"

The `Conversation` section contains the settings for UDS conversations with testers.
Parameter `WorkerThreads` denotes the number of worker threads, i.e., the number of UDS requests that can be processed in parallel.
Note that for each tester, at most one request is processed at any given time.

The parameter block `p2Timings` configures the values for the P2 and P2* timers in each of the four hard-coded sessions.
The unit for these settings is milliseconds.
The values are given as decimal numbers.

### Section "ServiceProcessors"

The parameter block `ServiceProcessors` configures the service dispatch table of the DCM.
It contains an entry for each SID that the DM can service.
Every entry must contain at least two values: `SID`, denoting the UDS Serivce ID (given in decimal) and "class", denoting the ara::diag::dcm::service::ServiceProcessorWithSid subclass that implements the service for the given SID.
All other entries are dependent on the ServiceProcessorWithSid implementation.
The ServiceProcessors provided by the DM core either take no additional options or take exactly two additional options:
* `allowedSessions`: An array containing the numeric IDs of the hard-coded sessions, in which this service is allowed to be accessed
* `multiplexer`: A parameter set used by ara::diag::dcm::service::DidHandler and ara::diag::dcm::service::RoutineHandler to identify which Data Identifier/Routine Identifier to map to what middleware service.

All numeric values are given as decimal numbers.

# Extending the DM Core {#extending}

This chapter describes how to extend the DM Core.
The first subchapter describes how to add an specific transport protocol instead or in addition to DoIP (called `Custom TP` in the following figure), while the second subchapter describes how to add an plug-in for diagnostic service processing.

\image latex diagnostic_service_handling.png "Diagnostic Service Handling"
\image html diagnostic_service_handling.png "Diagnostic Service Handling"

## Extending the Network Communication Capabilities {#extendnetwork}

In general, Network Communication for a given protocol is implemented in terms of two classes:
* A subclass of ara::diag::dcm::connection::UdsTransportProtocolHandler that represent the communication capability over a network technology or protocol
* A subclass of ara::diag::dcm::connection::Connection that represents the communication relationship between two nodes using the same network technology or protocol.

### Extending DoIP

If you are looking to extend the DoIP support in the DCM, look at ara::diag::dcm::connection::DoIpHandler and ara::diag::dcm::connection::DoIpConnection.
Most likely, you will want to extend ara::diag::dcm::connection::DoIpConnection::ReceiveMessages() and ara::diag::dcm::connection::DoIpConnection::HandleUdpMessage().

### Adding a new Network Protocol

If you are looking to add support for a new communication technology into the DM, you must provide additional subclasses of ara::diag::dcm::connection::UdsTransportProtocolHandler and ara::diag::dcm::connection::Connection that handle the communication and provide ara::diag::dcm::connection::UdsMessage objects to the upper layers of the communication.
See ara::diag::dcm::DCM::Initialize() for how to instantiate your new classes.

## Extending the Diagnostic Service Processing with Plugins {#extendserviceprocessing}

Plugins for the DM consist of the following:
* A *plugin folder* located in `plugins/`. The name of the Plugin Folder defines the name of your plugin.
* A file `plugins/pluginFolder/CMakeLists.txt` informing CMake about the existence of your plugin at compile time.
* A subclass of ara::diag::common::IDiagnosticManagerPluginFactory informing the DM about your plugin at
runtime, located in the namespace ara::diag::plugins::*pluginName*.
Furthermore, this class will provide runtime and storage to code in your plugin.

Note: You can find an example plugin under `plugins/plugin_template/`.
Feel free to copy the code to your own plugin directory and extend it there.

There is also the option to build a plugin in a separate project into a shared object and load it dynamically during runtime, for more information about this refer to [Dynamic Loading](@ref dynloading).

### DM Plugin Example

Below we will use the `DcmCalculator Plugin` that can be found in `ara-api/diag/diagnostic-manager/src/plugins` as an example.
To contribute a new plugin, proceed as follows:

1. Select a name for your plugin. In this example, we will call the Plugin `dcm_calculator_plugin_typed`.
2. Create the plugin folder `plugins/dcm_calculator_plugin_typed/`
3. Create a Class ara::diag::plugins::dcm_calculator_plugin_typed::DcmCalculatorPluginTypedPluginFactory.
Choose any location in your plugin directory for the header file, e.g., `plugins/dcm_calculator_plugin_typed/dcm_calculator_plugin_typed_plugin_factory.h`.

Currently, you can contribute subclasses of ara::diag::dcm::service::ServiceProcessorWithSid (handling a complete UDS Service), subclasses of ara::diag::dcm::service::DidHandler (extending the Core-provided ReadDid and WriteDid implementations) and subclasses of ara::diag::dcm::service::RoutineHandler (extending the Core-provided RoutineService implementation).
All instances must be created by methods of your PluginFactory, in the example of the `DcmCalculatorPluginTypedPluginFactory`.
The `DcmCalculator Plugin` provides subclasses of:
* ara::diag::dcm::service::DidHandler:
	* `DcmCalculatorWriteDidHandler_Input1`
	* `DcmCalculatorWriteDidHandler_Input2`
	* `DcmCalculatorReadDidHandler_Output`
* ara::diag::dcm::service::RoutineHandler
	* `DcmCalculatorRoutineHandler_Add`
	* `DcmCalculatorRoutineHandler_AddArg`
* ara::diag::dcm::service::ServiceValidation
	* `DcmCalculatorServiceValidation`

If your plugin requires additional setup or data structures, implement the respective code in the constructor of your PluginFactory.

#### Building Plugins

To enable your plugin, set the CMake option `PLUGIN_customCode` to `ON` or `SHARED`.
For the `DcmCalculator Plugin` example, run the following in your build tree: `cmake -DPLUGIN_dcm_calculator_plugin_typed=ON` or `cmake -DPLUGIN_dcm_calculator_plugin_typed=SHARED`, `ON` will embed the plugin in the DiagnosticManager binary, `SHARED` will compile the plugin into a shared object for dynamic loading.
We will discuss [Dynamic Loading](@ref dynloading) later.

##### Simple-Build Plugins {#simpleplugin}

In case your plugin only needs to build the files under its directory tree, i.e. it does not need to define additional targets and their dependencies, link external libraries, build sources from additional paths, or have generated files, follow these steps:
1. Create `plugins/customCode/CMakeLists.txt` with the following contents:
```
DEFINE_DM_PLUGIN("custom_code_plugin_factory.h")
```
   The argument to `DEFINE_DM_PLUGIN()` is the relative path from the `CMakeLists.txt` to the header file declaring
   CustomCodePluginFactory.
2. You have now defined an empty plugin. Proceed to implement any code you want to contribute to the DM.
3. CMake will automatically add all `*.cpp` files in `plugins/customCode/` and all of its subdirectories to the compile of the DM, the include directory will have the Project root directory and `source` folder.
Note that there is a slight pitfall: The directory `plugins/` is always part of the include path, regardless of the set of plugins that has been enabled.

##### Advanced-Build Plugins

In case the Simple-Build is not sufficient, follow these steps:
1. Create `plugins/customCode/CMakeLists.txt`
2. Use the created `CMakeLists.txt` file to define any additional targets, sources, builds, includes, etc.
3. Call the macro
```
 DEFINE_DM_MANUAL_PLUGIN(
    PLUGIN_HEADER
    PLUGIN_SOURCES
    PLUGIN_INCLUDES
    PLUGIN_GENERATED_SOURCES
    PLUGIN_CMAKE_TARGET_DEPENDENCIES
    PLUGIN_ADDITIONAL_LIBS)
```
where:
 1. `PLUGIN_HEADER` plugin main header file
 2. `PLUGIN_SOURCES` a list of plugin source files to be built
 3. `PLUGIN_INCLUDES` include directories
 4. `PLUGIN_GENERATED_SOURCES` source files that CMake would ignore if not present, note that they still need to be included in `PLUGIN_SOURCES`.
 5. `PLUGIN_CMAKE_TARGET_DEPENDENCIES` additional target dependencies that should be made before the build, e.g. generation targets.
 6. `PLUGIN_ADDITIONAL_LIBS` libraries added to either the executable or the plugin shared object, note that find_package and find_library commands should be called in the plugin's own CMakeLists.
 7. Optional 7th argument: plugin class name, if not given `${PLUGIN_NAME}PluginFactory` will be used by default, where `PLUGIN_NAME` is taken from the plugin source directory.

### DM Plugin Runtime Initialization

When starting, the DM first instantiates the ara::diag::common::IDiagnosticManagerPluginFactory implementations found in the active plugins.
It then queries these instances for ServiceProcessors and Handlers according to its configuration file.
For ServiceProcessors, it passes the SID, class name, and configuration subtree to the Factory.
If the factory can provide a ServiceProcessor for the respective configuration subtree, it must return a std::shared_ptr to a new instance of the ServiceProcessor.
If it cannot provide a ServiceProcessor, it must signal this by returning an empty std::shared_ptr.
The DM continues to try and find a Factory that can provide an implementation until any Factory does so or until it has queried every factory once.

When using ara::diag::dcm::service::ReadDid and ara::diag::dcm::service::WriteDid for the respective UDS service, these ServiceProcessors will use the given `root_factory` to find their respective Handler objects.

The new ServiceProcessor may optionally use the given root_factory object to query for additional Handler objects.
It again provides the Factory object with the configuration subtree for the requested handler.
As with ServiceProcessors, the Factory must return a std::shared_ptr to a new instance, if it can provide a handler, or an empty std::shared_ptr otherwise.

### DM Plugin Dynamic Loading {#dynloading}

The following is needed for a plugin to be dynamically loaded:

1. For a plugin to be dynamically loadable it needs to Declare the functions `GetDMPluginObject` and `DeleteDMPluginObject`. Refer to `dummyMiddleware` plugin for a sample of their declaration and implementation.
2. For DiagnosticManager to attempt to dynamically load a plugin it needs the path of that plugin to be added to the configuration under "Plugins".
Check `etc/dcm_cfg.json` for an example of adding this path to the configuration.

The user has 2 options for building plugins in shared objects to be loaded later:

#### a) Building from inside the DiagnosticManager build tree

`SHARED` option for a plugin builds it into a shared object instead of linking its code in the executable, to give the option to build a plugin and dynamically load it later, dynamic loading gives the possibility to build a plugin from even a completely separate project and dynamically load it in DiagnosticManager in runtime.

Additionally the preprocessor macro `PLUGIN_IS_SHARED` is defined for all the plugin sources in case the `SHARED` option is selected for that plugin, to facilitate adding/removing code that is specific to the `SHARED` or static option if the plugin is built in DiagnosticManager build tree.

#### b) Building from a completely separate project
Please refer to the documentation of DMCommon Library and example under `diag/doc/lib_dm_common_example`.
