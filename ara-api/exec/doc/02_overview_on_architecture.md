Overview on architecture {#overview_on_architecture}
====================================================

# Design approach / Design principles {#design_approach}

The implementation of Execution Management provides different deliverables.
Two of them are libraries, StateClient and ExecutionClient, designated for use by applications.
The ExecutionClient library shall be used by all applications that report their ```ExecutionState::Running``` to Execution Manager after the application has started successfully.
The StateClient library is designed for use by State Management to request Function Group State transitions or to obtain the ExecutionError if a Function Group has entered Undefined Function Group State after some error has occurred.
A third deliverable is the Execution Manager itself that provides the actual Execution Manager application.
The Execution Manager application is the main deliverable provided by the Execution Management Functional Cluster.
It is the first process of the Adaptive Platform.
After being started by the Operating System, Execution Manager takes over the responsibility to start and terminate applications on the Adaptive Platform.
It starts and terminates processes only on request by State Management which is responsible for switching the states of Function Groups on the Adaptive Platform.
Execution Manager monitors that start and termination work properly.
If it detects a failure, e. g. if a process does not start properly and a process terminates unexpectedly, it will report this failure to State Management and State Management will take appropriate actions by requesting new Function Group State transitions.
Execution Manager itself is not responsible for providing any such recovery actions.

The remaining parts of the implementation of the Functional Cluster Execution Management are only for internal use, such as the Pipes used for communication between Execution Manager and ExecutionClient or StateClient or serialization and deserialization methods required for the communication via the Pipes.


# Class Overview {#class_overview}
This section shall provide an overview over the most important classes in the implementation of Execution Management.
It starts with an overview over the Execution Manager itself.
After that, details about ExecutionClient and the StateClient will follow.

## Execution Manager

The Execution Manager is the main deliverable provided by the Execution Management functional cluster. It implements most of the features described in the Specification of Execution Management.
It assumes the role of the first process in an AUTOSAR Adaptive Platform System, which is executed after the operating system startup and therefore is the parent of all other processes including platform-level application processes and user-level application processes.

The five most important classes managing the majority of Execution Management's logic are:
- ```ExecutionManager```: This class contains the entry point of the Execution Manager application. There is only one instantiation of this class as there is only one Execution Manager running per Machine. The most important tasks handled in this class are the management of the Platform Startup, the processing of reports from ExecutionClients and StateClients.
- ```ModelledProcess```: This class contains attributes and methods that shall be executed per single Process. Per StateDependentStartupConfiguration configured in the Execution Manifest, there will be one instantiation of class ModelledProcess. All instances of class ModelledProcess are created during Platform startup when the Execution Manifests are parsed by Execution Manager.
- ```FunctionGroup```: This class represents the ExecutionManager internal handling of Function Groups and their states. During Startup, Execution Manager parses the Machine Manifest that contains information about all available Function Groups and their states on the Machine. For each, Execution Manager instantiates an instance of class ```FunctionGroup``` and assigns the obtained states to it. When parsing the Execution Manifests, Execution Manager will then know in which Function Group State an application shall run. Execution Manager assigns the instances of ```ModelledProcess``` that it creates to the appropriate Function Group States. Additionally, it sets the current Function Group State of all Function Groups to the mandatory initial Off state. Only the central Function Group MachineFG is set to Startup state as all of this happens during Platform Startup. When executing Function Group State transitions, Execution Management will set the current state of each Function Group according to the requested state. In case a process crashes or the state transition is not successful, Execution Manager will set the Undefined Function Group State and set the configured execution error for the affected ```FunctionGroup``` instance.
- ```StateChangeHandler```: The ```StateChangeHandler``` class is responsible for executing FunctionGroupState transitions in EM by terminating and starting the respective processes. Execution Manager will regularly check with the ```StateChangeHandler``` whether a state transition is finished, but returns to its main activity loop in between. If a transition is ongoing and a new state is requested for the FunctionGroup under transition, Execution Manager will cancel the ongoing transition and accept the new state.
- ```SystemComponents```: There are a number of system applications that are required to run on the APD, but are not Adaptive Applications. Most prominently, these are the dlt-daemon and the SOME/IP daemon. Both applications are started by Execution Manager before the initial switch to Machine state Startup. That ensures that these applications are already available when the actual Platform and other Adaptive Applications are started. Also, they are the last applications to be shut down (besides Execution Manager itself) when the Shutdown state is entered. In case a system component application cannot be started properly or crashes right away, Execution Manager will stop further startup and go to Unrecoverable state. It should then be checked why the crash has happened to offer a viable working system to the Adaptive Applications.

Additionally, the following classes provide important pieces of functionality to Execution Management:
- ```MachineManifest```: During Startup of the Platform, Execution Manager is responsible to open the Machine Manifest and obtain information about
  - the available Function Groups and their states,
  - the configured Resource Groups,
  - the default timeout values for processes start and termination.
  This functionality is covered by class ```MachineManifest```. Execution Manager creates an instance of the class and calls the appropriate get methods to save the desired information.
- ```ExecutionManifest```: After reading the Machine Manifest, Execution Manager will parse the Execution Manifests of all applications installed under a specified root path. For each Manifest, an instance of class ```ExecutionManifest``` will be created. Using the manifestreader library of the Demonstrator, the information contained in the Execution Manifest is extracted. Execution Manager will save this information into its instances of class ```ModelledProcess``` described above.
- ```ExecutablesHandler```: The ExecutablesHandler is the central place to manage information about the Executables and the associated Execution Manifests. At startup, Execution Manager initializes an instance of ExecutablesHandler and provides it with the necessary information (for example, the existence of Machine-wide environment variables or the existence of a default timeout for applications) that all Executables need to be aware of. ExecutableHandler then uses an instance of the ExecutablesParser class to parse the directories specified by the rootPath of the system and search for Executables. These Executables together with their Execution Manifests will then be stored by ExecutablesHandler which will also then create all required ModelledProcess instances and assign them to the appropriate FunctionGroupState. When an Update has happened, Execution Manager needs to reparse the entire directory to detect all changes to the Execution Manifests. This is handled by ExecutablesHandler as well. If any error occurs (for example, the Function Group State of a changed Executable is not Off), the Reparsing will fail. As soon as proper Update handling is available, it will then be SM's and UCM's responsibility to revert the update if the reparsing failed.


### Process start and termination
Starting and terminating processes is the most important responsibility of Execution Manager.
Therefore, this section provides a brief description about the underlying mechanisms.

The Demonstrator implementation of Adaptive Platform is built on top of Linux, having the applications run temporally and spatially separated. One of the key aspects, which has been stressed during the Adaptive Platform standardization process, was the opportunity of having the applications running isolated from each other, being free from any type of interferences. The POSIX processes and its associated mechanisms offered by Linux fit perfectly into this picture. The following POSIX mechanisms are used to implement a Process lifecycle of an Adaptive Application.

A combination of the _fork()/execv()_ POSIX calls is used to execute a Process of an Adaptive Application. The _fork()_ function will create a new child process derived from the Execution Management process. A call to _execv()_ replaces the derived process image with a new image of the creating process of the application.

Process termination is implemented by sending the _SIGTERM_ or _SIGKILL_ signal to it. An assumption is that all Processes shall run in a cooperative fashion, which means they shall react on receiving the _SIGTERM_ signal and properly exit in a certain period of time. If this does not happen in the specified term by any reason, the _SIGKILL_ signal will be sent in order to forcibly terminate the Process.

### Environment Variables 
It is possible to define additional variables, so called Environment Variables.
Environment Variables can be defined per Machine or per StartupConfig.
Environment Variables will be passed to the process during process start.

Machine specific Environment Variables are part of the Machine Manifest.
During Startup, Execution Manager parses the Machine Manifest and reads the Machine specific Environment Variables and passes them to each ModelledProcess instance during creation.
Process specific Environment Variables are contained in the Execution Manifests of the respective processes.
During parsing of the Execution Manifests, Execution Manager extracts the Process specific Environment Variables.
As the process specific variables shall precede the Machine specific ones, Execution Manager compares all Environment variables and will only pass the Machine specific ones if the process does not define the same Environment Variable with another value.

## ExecutionClient
The ExecutionClient is a library provided by the Functional Cluster Execution Management that shall be used by Platform and user applications to report ```ExecutionState::kRunning``` when they have started properly.
In fact, it is up to the application developer to judge at which point the application has finished its startup and can report that it's running properly.
By default, all applications shall report their ExecutionState.
Only if the application is explicitly configured to be non-reporting, EM does not expect a report of the ExecutionState.
The ExecutionClient class provides a default constructor and the public method ```ExecutionClient::ReportExecutionState(ExecutionState state)``` that has to be used to report the Running ExecutionState.

The following code snippet demonstrates the use of an ExecutionClient in an application.

```cpp
...
#include "ara/exec/execution_client.h"
...

int main()
{
  // call to ara::core::Initialize(), create logger, ...
  ...

  // ExecutionState reporting
  ara::exec::ExecutionClient executionClient{};
  ara::core::Result<void> executionStateReportResult = executionClient.ReportExecutionState(ara::exec::ExecutionState::kRunning);
  
  if (executionStateReportResult.HasValue()) {
    log.LogInfo() << "Successfully reported ExecutionState Running.";
  } else {
    // error handling, at least emit log message
    // if desired, apply additional, project specific actions, maybe relying on the returned error code.
    log.LogError() << "Could not report ExecutionState Running";
  }

  // continue with application code
  ...
}
```

Some important usage advices:
- in general, all applications that interact with the ara framework shall report their ExecutionState. Only applications that do not or only hardly interact with the Adaptive Platform might be configured as non-reporting.
- if Execution Manager expects an ExecutionState report from an application, but does not receive one, it will treat this as an error, terminate the process and let the affected Function Group State transition fail.
- if Execution Manager receives an ExecutionState report from a process that shall not report its ExecutionState, it will not accept the call and return an error to the ExecutionClient. The ExecutionClient will treat this error as a Violation and call ```ara::core::Abort()``` which will abort the application.

A brief class diagram looks like this.
\image latex executionclient.png "Class diagram of ExecutionClient." width=7cm


## StateClient
The StateClient library is designed for use by State Management.
State Management is the central part of the Platform that manages the states of all Function Groups.
If State Management wants to set a new Function Group State, it uses ```StateClient::SetState()``` to inform Execution Manager about this transition.
Execution Manager is then responsible to evaluate the request, terminate processes that shall no longer run in the requested state and start processes that are required in the new state, but not in the current state.

If the request is invalid, e. g. because the Function Group State does not exist, Execution Manager will decline the request and report the appropriate error code back to State Management. 
Additionally, if some failure occurs during the transition, e. g. if a process crashes at start, Execution Manager will detect this and report the appropriate error code back to State Management.

A simple usage example for the StateClient can be found here:

```cpp
...
#include "ara/exec/state_client.h"
...

int main()
{
  // Initialization and ExecutionState report.
  ...

  ara::exec::StateClient stateClient([](const ara::exec::ExecutionErrorEvent&){});

  ara::core::Future<void> setStateFuture = stateClient.SetState(functionGroupState);
  ara::core::Result<void> setStateResult = setStateFuture.GetResult();
  if (setStateResult.HasValue()) {
    log.LogInfo() << "State transition successful.";
  } else {
    // treat the failure, e. g. log the event and try the FG state Off.
    log.LogError() << "State transition failed";
    ara::core::Future<void> anotherSetStateFuture = stateClient.SetState(functionGroupStateOff);
    ...
  }
}
```

The implementation of the three public methods, ```SetState```, ```GetInitialMachineStateTransitionResult```, ```GetExecutionError``` uses an internal class ```StateClientImpl``` that takes care of preparing the requests for sending, sending and receiving the response from Execution Manager.
A brief overview can be found in the class diagram below:

\image latex stateclient.png "Class diagram of the StateClient library. The public methods of StateClient make use of an additional internal implementation not visible to the user of StateClient APIs." width=15cm

# Start-up sequence overview {#startup_sequence_overview}

Execution Manager is started as the first process of the Platform by the Operating System.
The _main()_ function of Execution Manager
1. checks the passed parameters to the _main()_ function. If there are parameters, the default root directory path `/` will be replaced by the passed one.
2. redirects the log output to file under `/var/redirected/execution-manager`.
3. builds the main object and starts initialization.

During initialization,
1. Execution Manager will read the Machine Manifest under `rootPath + etc/system/machine_manifest.json`, extract the Function Groups and their states, the resource groups and the default application timeout. Please note that this path is currently hardcoded.
2. Then, the cgroups will be initialized.
3. After that, Execution Manager will load the configuration of all processes that are installed under `rootPath + opt/`. Additionally, it will also search for a file `rootPath + var/lib/apd_ucm/PROCESSES.json` managed by UCM that contains paths to processes managed by Update and Configuration Management and are designed for update demonstrations.
4. As the last initialization step, Execution Manager will set up the find_process_wrapper that allows to identify running processes by their pid.
5. Execution Manager runs a script to initialize the network which might be required if network file systems shall be used in the future.
6. As the last step of its internal initialization, Execution Manager will start the system component applications. By default, these are the dlt-daemon and the SOME/IP daemon. Further system component applications may be added by extending the ```SystemComponents``` class.

After this, Execution Manger starts the initial switch to MachineFG state Startup and starts all processes that are configured to run in this state.
It then enters its main loop and permanently checks
- whether all processes are still running or any have terminated,
- whether any Function Group has entered Undefined Function Group State and
- whether there are any requests from a StateClient instance.

If there are any state transition requests, Execution Manager will process the request:
1. It checks whether the request is a state transition request, a request for getting the configured ExecutionError or a request for getting the state of a Function Group and dispatches the request accordingly.
2. If the request is initiated by an application that is not configured to be a State Management process, the request will be rejected immediately.
3. If the request is accepted, the appropriate actions are carried out.

If the request is a state change request, Execution Manager will
1. check that the request is actually valid and references an existing Function Group State,
2. calculate the required processes in the requested state and create a list of processes to be terminated and a list of processes to be started,
3. terminate the appropriate processes and start the appropriate processes.
   
Execution Manager will supervise that all processes start properly. 
In case a process crashes or the start of a process results in a timeout, Execution Manager will stop the state transition, set the affected Function Group to Undefined Function Group State, set the configured ExecutionError and report the appropriate error code to State Management via the StateClient interface.



# Used OSS components {#used_oss_components}
This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS           | Version  | Explanation                    | Binding                            | License                    | License Version |
| :------------ | :------- | :----------------------------- | :--------------------------------- | :------------------------- | :-------------- |
| -GTest/GMock- | -1.8.1-  | - Unit Testing-                | - static library-                  | -BSD-                      | -NA-            |
| -Boost-       | -1.72.0- | - Interprocess communication - | - header only, statically linked - | - Boost Software License - | -1.0-           |
