Implementation Details {#implementation_details}
================================================
This chapter describes the current implementation details of the APD's State Management Functional Cluster.

# Lifecycle Handling
\image latex ClassesLifecycle.png Classes related to the lifecycle in State Management. width=14cm

State Management is implemented as an Adaptive Application. It is therefore started and terminated by Execution Manager.
The ```LifeCycle``` class is responsible for the State Management lifecycle.
Its tasks are starting and executing a run loop of the central ```StateManager``` class and set up the signal handling to take necessary steps to shut down State Management.
```StateManager``` on the other hand is responsible for the actions at startup and manages the states
of each FunctionGroup. For more information about this class, see \ref handling_state_requests .

# Reading from external files
\image latex ClassesFileReading.png Classes related to reading files and manifests in State Management. width=16cm

State Management must know about every available FunctionGroup. Therefore, it reads the Machine Manifest
(stored in ```/etc/system/machine_manifest.json```)
with the class ```MachineManifest```. It extracts the information about the existence of each FunctionGroup
and the associated FunctionGroupStates. 
The State Management specification foresees the ability to disable certain FunctionGroups.
The information about disabled FunctionGroups are given as so called calibration data.
The APD implementation handles this with the ```CalibrationData``` class.
Similar to the Machine Manifest, a second JSON file in ```/etc/system/calibration_data.json``` is used to specify disabled FunctionGroups.
The class reads all disabled FunctionGroups from this file.
The path, like the path to the Machine Manifest, is hard-coded in the implementation.
State Management will reject requests to change the state of disabled FunctionGroups.

# Collecting State Requests {#collecting_state_requests}
\image latex ClassesCollectingStateRequests.png Classes that collect state requests in State Management. width=16cm

State Management can receive external state requests from multiple sources. 
The ```StateRequestBuffer``` class is used to collect all state requests in one place, and is called synchronously and asynchronously.
The buffer is currently implemented as FIFO and State Management takes care of the requests in order.
It is possible to prioritize some requests over other, for example requests for the treatment of errors in FunctionGroups.
State requests can be triggered from State Management itself, or by Adaptive (Platform) Applications.
State Management provides service interfaces for this purpose.
The ```UpdateRequest``` class handles requests from UCM and the ```TriggerIn``` and ```TriggerInOut``` classes
take care of requests from Adaptive (Platform) Applications.

# Handling State Requests {#handling_state_requests}
\image latex ClassesStateRequestHandling.png Classes related to state request handling in State Management. width=16cm

The ```StateRequestBuffer``` is constantly inspected in ```ProcessStateRequest()``` of ```StateRequestProcessor```.
```ProcessStateRequest()```is periodically called within the ```Run()``` method of ```StateManager```.
If a ```StateRequest``` is contained in the buffer, it is first checked by State Management.
Assuming it has been accepted, ```EmFacade``` sends the request to EM using the ```StateClient``` interface.
The result of the request from EM is then validated by ```RequestResultEvaluation```.

# Error Handling
\image latex ClassesErrorHandling.png Classes related to error handling in State Management. width=16cm

If an error occurs in a FunctionGroup and sets it into an undefined state, ```EmFacade``` notifies ```ErrorHandler``` about this.
The current implementation of State Management then tries to set this FunctionGroup into the Off state with high priority. Because setting the MachineFG to the Off state would result in a Shutdown of
the system, an undefined state within MachineFG is handled by a transition to the Parking state.
It is planned to add the treatment of PHM related errors in the ErrorHandler class.

# Updating
\image latex  ClassesUpdateSession.png Classes related to Update. width=16cm

The update process in State Management is triggered via the ```UpdateRequestService``` interface.
StateManagement checks if the machine is in a suited state.
This includes the following preconditions:
 - FunctionGroup MachineFG is currently not in a state transition.
 - FunctionGroup MachineFG is in Parking state.

The ```UpdateManager``` then takes control of the state change request handling.
Beginning with the update, StateManagement will reject any state change requests for the updating FunctionGroups and requests to shutdown the machine. This is done to minimize interference with the critical update sequence.
Only the ```UpdateManager``` can insert state change requests to the Off and Verify state for the affected FunctionGroups, which is necessary for the prepare and verify step of an update.
Note that the functionality of the ```UpdateRequestService``` is currently not enabled due to required changes
in the implementation of Update and Configuration Management. Until then, the service is limited to write log messages when it is called.

\image latex SequenceUpdateRequest.png Sequence diagram for updating. width=14cm

# Trigger Service Interfaces
By the specification ```TriggerIn```, ```TriggerInOut``` and ```TriggerOut``` can be used by Adaptive Applications to set and get the internal state of State Management.
The current implementation of State Management in the demonstrator does not define internal states explicitly yet, although it is planned for a future release.
With this restriction the state of State Management in the demonstrator can be assumed by the accumulation of the current states of all defined Function Groups
and the Trigger Service Interfaces can be used for setting and getting states of a particular Function Group. 

The following must be applied by an Adaptive Application:
1. A service instance manifest must exist with the configuration of ```RequiredSomeIPServiceInstance``` and ```ServiceInstanceToMachineMapping```.
2. A configuration of ```RPortPrototype``` and ```ServiceInstanceToPortPrototypeMapping``` must exist.
3. The generated service proxy has to be used in the implementation.
4. The field ```Trigger``` of ```TriggerIn``` and ```TriggerInOut``` can be set to send a state request to State Management.
5. The field ```Notifier``` of ```TriggerInOut``` and ```TriggerOut```can be used to subscribe for notification about the latest change in state of a Function Group.

# Other Service Interfaces
The service interface ```RoutineServices``` is specific to the demonstrator and is not defined by AUTORSAR.
It allows to get and set the state of MachineFG via a diagnostic routine. The Diagnostic Manager is responsible to connect the external tester with this Diagnostic Service Interface. This setup is required by System Tests.

# APD specific parts
StateManager takes care of numerous decisions that are not described in the specification and are therefore project specific.
The implementation approach of the APD StateManager tries to separate the logic for a number of reasons.
1. To improve the testability.
2. To make it obvious which parts of the code contain APD specific logic.
3. To make it easy to exchange the logic.
4. To prepare for the implementation of the state machine chapter.

From an architectual standpoint, the logic is hidden behind Strategy interfaces. The following figure shows all these strategies State Management implementation.
\image latex ClassesStrategies.png Strategies containing APD specific logic. width=14cm

| Strategy                 | Responsibility                                                                         |
|--------------------------|----------------------------------------------------------------------------------------|
| RequestResultStrategy    | Evaluates the response of EM for a state request and triggers relevant actions.        |
| ResultStrategy           | Evaluates a state request before it is sent to EM.                                     |
| StartupStrategy          | Defines actions on the Startup of the Machine, e. g. which FunctionGroups to activate. |
| ShutdownStrategy         | Defines actions before the Shutdown of the Machine.                                    |
| UndefinedFGStateStrategy | Decides about the reaction if a FunctionGroup is failed and set to the Undefined state.|
| UpdateDecisionStrategy   | Checks if the Machine is in a suited state for an update.                              | 

# Startup Sequence
Currently, the following startup sequence is implemented:
1. EM starts the State Management process during switch to MachineFG State Startup.
2. As a first step, it registers the various Service Interfaces that are already implemented. For details about the Service Interfaces, please see \ref collecting_state_requests.
3. Next, State Management obtains all available FunctionGroups and FunctionGroupStates from the Machine Manifest.
4. State Management reads the deactivated FunctionGroups from the calibration data.
5. After that, it checks that the initial transition to MachineFG State Startup was successfully performed by Execution Management by calling ```StateClient::GetInitialStateTransitionResult()```. In case no response is received from Execution Manager in a specified time or any other non fatal error occurs,
State Management tries to repeat the call three times.
6. Now, State Management takes over the responsibility of triggering FunctionGroup or Machine State transitions. First, State Management shall switch MachineFG into Driving state.
7. From now on, State Management listens to input from the command-line tool and triggers state transitions after input from the command-line tool or from other applications.

\image latex SequenceStartup.png Sequence diagram for APD's current startup of State Management for the RadarFusionMachine. width=14cm

# StateRequests via Trigger Interfaces
The following image shows how an Adaptive Application requests a state change via the service interface TriggerIn.
The request is stored in the ```StateRequestBuffer``` and processed by ```StateManager```.
The Adaptive Application gets to know about the transition with the TriggerOut interface.
\image latex SequenceStateRequest.png Sequence diagram for APD's current startup of State Management. width=14cm
