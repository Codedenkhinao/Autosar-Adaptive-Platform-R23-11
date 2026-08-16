Supported use cases and scenarios {#design_approach}
====================================================
This chapter provides an overview over the supported use cases and test scenarios for APD's State Management implementation.
All use cases cover interaction of State Management with other Functional Clusters, such as Execution Management, Update and Configuration Management or Platform Health Management.
Also, some State Management internal functionality will be part of these use cases.
Here, it is again worth mentioning that this internal functionality is not standardized and highly project-specific.

The chapter consists of two parts.
The first part of this chapter provides an overview over the setup of the APD with respect to FunctionGroups and their states.
Additionally, it contains a description of the smtool with which users can trigger Function Group State changes.
For now, the only implemented interaction scenarios for State Management are with Execution Management.
A dedicated section in the first part of this chapter gives details about these scenarios.

The interaction scenario of State Management with Platform Health Management for application supervision is not supported yet. The interaction with Update and Configuration Management is partially present but needs
further steps to function properly within the APD.
This will be implemented in future releases.
Details about the currently foreseen scenarios can be found in the second part of this chapter.
Please note that these descriptions are only plans and will be refined during future work.

Not every application is installed on every machine available for the APD.
While the State Management application is available on all machines, other applications might not.
In the following, we will implicitly consider the RadarFusionMachine if not stated otherwise.
Adaptations on the other machines will be marked as such.


# Command line tool for manual State Management control (smtool)
In order to manually switch Function Group States or the Machine States, there is a command line tool interacting with
State Management. The tool is called ```smtool```. The tool is started from command line by the user to perform a single task,
display its result and terminate. This means, ```smtool``` cannot be managed by Execution Management nor belong to any
Function Group. The current version of ```smtool``` handles requests from the user for setting and reading of the state of
a particular Function Group, including MachineFG.

The tool is available on the RadarFusionMachine and RadarFusionWRSOMEIPMachine.


## smtool usage
The ```smtool``` recognizes the following commands:
- ```setstate```,
- ```getstate```,
- ```getfgs```.


Usage of the tool:
- ```smtool setstate <StateName>``` - set state of *MachineFG* to *StateName*
- ```smtool setstate -g <FunctionGroupIdentifier> <StateName>``` - set state of a Function Group identified by
*FunctionGroupIdentifier* to *StateName*
- ```smtool getstate``` - show state of *MachineFG*
- ```smtool getstate -g <FunctionGroupIdentifier>``` - show state of a Function Group identified by
*FunctionGroupIdentifier*
- ```smtool getfgs``` - show all Function Groups (command not implemented yet)
- ```smtool getfgs -v``` - show all Function Groups including their states  (command not implemented yet)


Examples of usage in *RadarFusionMachine*:
- ```smtool getstate``` - shows the current state of *MachineFG*
- ```smtool getstate -g /ara/apd/function_group_sets/DevelopmentFunctionGroups/UpdatableApplicationFG``` - shows the current state of *UpdatableApplicationFG* Function Group
- ```smtool setstate Parking``` - sets state *Parking* to *MachineFG*
- ```smtool setstate -g /ara/apd/function_group_sets/DevelopmentFunctionGroups/UpdatableApplicationFG Running``` - sets state *Running* to *UpdatableApplicationFG*

The user runs ```smtool``` with appropriate parameters in a command line and receives the result displayed in the console.
Invoking ```smtool``` with incorrect command or incorrect parameters results in displaying an error message followed by
information of how to use the tool.

The tool is able to provide information about current state only of Function Groups that states have been set by State
Management (including state changes triggered by ```smtool```).
Note: On the WRSomeIP machine, the ```WRSOMEIP_CONFIG_PATH``` environment variable has to be set during the call (e.g. ```WRSOMEIP_CONFIG_PATH=/etc/wrsomeip.json smtool setstate <StateName>``` ).


## smtool implementation details
The tool consists of two parts:
- Smtool Client - main part of the tool. It is started by the user in a command line. The Smtool Client parses the input
from user, checks if it is valid, sends valid command to State Management, waits for the response and displays the result
in the console;
- Smtool Server - a part of State Management that listens to Smtool Client's requests, performs requested actions and
sends back a response with result.

Initially, the communication between Smtool Client and State Management was based only on UNIX pipes. The main purpose
of usage of Smtool Server is handling of the pipe-based communication at State Management side. As the ```smtool``` is
application software, it shall use the Trigger_In and Trigger_Out Service Interfaces of State Management. It is already
applied for ```setstate``` command. The ```getstate``` command handling is still based on usage of pipes, so until it is
not changed the Smtool Server is needed.

The command ```getfgs``` is not implemented yet. It is recognized by the tool as a correct command, but it will not
display the expected result.

All ```smtool``` messages are formulated as logs and they are printed in console. There is no distinction between
the application logs and information requested by user. Currently ```ara::log``` is not used, the tool has own logging
mechanism (provided by ```apd::smtool::Logger``` class).

Execution Management does not provide interfaces to obtain current state of a Function Group. When state of a Function
Group is changed by State Management - no matter if the transition is triggered externally or by State Management internal
logic - then State Management saves internally the resulting new state of the Function Group (the requested state or
undefined state in case of failure). The saved state is provided as a response when State Management is asked about
a current state of a Function Group. When there is no saved state (there has not been any transition done by State
Management for the Function Group) the ```getstate``` command of ```smtool``` will show error message informing that
the state cannot be obtained.


# Current FunctionGroups in the APD
The figure below shows the currently used FunctionGroups and their states.
Most applications are part of the mandatory MachineFG.
A new Function Group Sensor has been added that can be brought to Running state with the smtool.
In this state, an application called Sensor Demo Application will be executed.
The two other states, Calibration and Probing, were added to illustrate the interaction of State Management and Execution Management during Function Group State transition.
More details about these interaction scenarios and the applications running in these two states can be found in Section 2.1.2 of this document.

The Updatable Function Group to whom the updatable application is assigned to is currently only used by Update and Configuration Management, but could be included in future implementations of an update campaign for State Management as well.

\image latex function_groups_sm_scenarios_current_state.pdf "Current FunctionGroups and states that are used in the APD. Most applications are part of the mandatory MachineFG. A new FunctionGroup Sensor has been added to the system. The FunctionGroups used for EM-SM interaction are in the red box." width=17cm

In order to be able to switch states of the three FunctionGroups, there is the so called smtool, a command-line tool that listens to command line input to trigger Function Group State transitions.
The following section provides a description and a user guide with examples on how to use the smtool to manually trigger state transitions.


## Implemented interaction scenario between EM and SM
State Management and Execution Management interact heavily during Function Group State transition.
When State Management triggers a Function Group State transition, Execution Management will terminate and start processes according to the information obtained from the Execution Manifests.
Execution Management is responsible to monitor whether start and termination work properly.
The following two scenarios shall be implemented.

### EM-SM interaction on Enter timeouts during Function Group State transitions

In order to test the correct behavior of both Execution Management and State Management, the following setup is implemented:
- new Function Group Sensor is added with states Running, Calibration, Probing, Verify and Off.
- a new application SensorDemoApplication is assigned to the Sensor Function Group and configured to be executed in Running, Calibration and Verify state.
- additionally, an application called Faulty Calibration Application is added to the Sensor Function Group and configured to run in the Calibration state.
- after having switched MachineFG to Driving state, Function Group Sensor can be switched to the Running state with the smtool.
- if a state transition to Calibration state is triggered, Execution Management will start the Faulty Calibration Application whose start results in an enter timeout as this application does not report its Execution State although its configuration requires it to do so.
- EM then terminates the faulty application again, declares the state transition failed and sets the Function Group State to Undefined Function Group State.
- The user is notified that the Function Group State transition is not successful by smtool and can decide to trigger additional Function Group State transitions.

### EM-SM Interaction on Unexpected Termination of a Process
Another supported use case of an interaction between Execution Management and State Management is the occurrence of Unexpected Termination.
Unexpected Termination can happen in different scenarios,
- termination with an exit code other than 0 (EXIT_SUCCESS),
- termination of a reporting Process at start during a Function Group State transition,
- self-termination of a Process that is configured to terminate only on Execution Management's request.

For now, unexpected termination of a reporting Process during Function Group State transition is implemented.
- the setup of Function Group Sensor shall be used.
- a new application FaultyProbingApplication is added to Sensor Function Group and configured to be executed in Probing state.
- this application is configured as a reporting Process with termination behavior ```PROCESS-IS-NOT-SELF-TERMINATING```.
- without doing anything, FaultyProbingApplication terminates with exit code ```EXIT_FAILURE```.
- if a state transition to Probing State is triggered, Execution Management will first terminate the SensorDemoApplication and then start FaultyProbingApplication.
- FaultyProbingApplication directly terminates and Execution Management will register the unexpected termination.
- Execution Management stops the state transition and reports error code ```kUnexpectedTerminationOnEnter``` back to State Management.
- the user is notified that the Function Group State transition is not successful by smtool and can decide to trigger additional Function Group State transitions.

\image latex UnexpectedTermination.png "Unexpected termination at process start during Function Group State transition. The unexpected termination will lead to a failed state transition." width=14cm


# Future implementation plans
State Management is a central part of the Adaptive Platform and interacts with different platform components, such as Execution Management, Update and Configuration Management, Platform Health Management and Diagnostic Management.
Additionally, interactions with Applications are in the scope of State Management as Applications might require to obtain State Management internal information about Function Group or Machine States or might want to trigger a State transition of specific Function Groups or the Machine.

The unit of operation that State Management deals with is the Function Group with its respective states.
Therefore, the APD needs to provide different Function Groups. 
Currently, the following setup is foreseen.
- add Localization Function Group and assign the fusion application to it
- assign the radar application to Function Group Sensor 
- add a new Function Group "MonitoredFG" with a (possibly multi-threaded) application that shall be supervised by PHM
- create at least one SoftwareCluster "RemovableCluster" with Function Group "RemovableFG" that can be removed by UCM
- allow UCM to add a new SoftwareCluster "InstallableCluster" with Function Group "InstallableFG"

The currently planned FunctionGroups and their states are also displayed in the following figure.
It also groups the FunctionGroups according to the various interaction scenarios of State Management (with Execution Management, Update and Configuration Management and Platform Health Management).

\image latex function_groups_sm_scenarios_planned.pdf "Overview over required FunctionGroups and their states for the currently planned State Management use cases" width=17cm


## Changes in smtool
The current implementation of ```smtool``` provides basic functionality: setting and reading state of a Function Group. The changes planned for the tool include:
- remove usage of UNIX pipes for communication between Smtool Client and State Management; it is planned to be replaced with Trigger-In/Out services;
- implement ```getfgs``` command for reading all the configured Function Groups and their possible states;
- add to output of ```getfgs``` command the current state of each Function Group;
- add the ```smtool``` to all machines that run State Manager;
- separate the application logs from the response provided to user;
- redirect logs to a file and start using of ```ara::log``` for logging.


## Test scenarios {#test_scenarios}
This section provides an overview over the different test scenarios in which State Management contributes. State Management and Execution Management are tightly coupled as Execution Management is responsible for starting and terminating processes during FunctionGroupState transitions triggered by State Management. Therefore, there are various scenarios that take Execution Management into account. Other Functional Clusters that are part of test scenarios are for now Update and Configuration Management and Platform Health Management.


### Recovery action after PHM detected supervision failure
Platform Health Management (PHM) supervises applications by checking whether these applications report their checkpoints in time.
If PHM detects that an application does not report its checkpoints any more (as the application might have crashed) or that it did not report them in time, PHM changes the supervision status and notifies State Management about the supervision failure.

Platform Health Management provides virtual functions ```RecoveryAction::RecoveryHandler``` and ```HealthChannelAction::RecoveryHandler``` that State Management must implement.
PHM will call these functions in order to notify State Management about supervision failures.
It is important that State Management sends a return message to PHM in time as PHM must make sure that State Management actually received the notification and takes care of the recovery action.

State Management is now responsible for error recovery.
This recovery can result in State Management switching the Function Group State (or Machine State) so that the process in which the supervision failure occurred is started in another StartupConfiguration.

\image latex SupervisionFailureRecovery.png "PHM supervision failure leads to FunctionGroupState change by StateManagement" width=15cm

The following PHM supervision failure scenario is currently foreseen:
- add new FunctionGroup "MonitoredFG" with states Running, Verify and Off.
- via smtool: switch MonitoredFG to state Running.
- this spawns an application with two threads both registering a SupervisedEntity.
- the second thread hangs after 5 seconds and does not report its Checkpoint in time.
- PHM detects this failure and changes the GlobalSupervisionStatus and notifies State Management.
- State Management switches the FunctionGroup to state *Off*.
- Execution Management performs the termination of the process.


### State Management during Update Campaigns
Update and Configuration Management is responsible to update, install and remove Software Clusters.
It interacts with State Management so that these update operations can be performed safely and successfully.
If application software is replaced by another version, this application first has to be terminated.
Therefore, State Management processes the Update Request from UCM and sets the state of the affected Function Groups to Off.
Execution Management then terminates the processes and the update can be installed.
After installation, a reboot may be needed.
Alternatively, Execution Management needs to reparse the updated or newly installed Execution Manifests in order to update its internal information about the updated processes.
After either a reboot or a reparsing during runtime has happened, State Management has to trigger the Verify Function Group State in which all applications of the affected Function Group are started to check whether they are properly running.
If this is successful, State Management will end the update campaign and set the affected Function Groups back to the desired state.

The situation is similar for the installation of a new Software Cluster.
After installation, all Function Groups claimed by this Software Cluster are set to Verify state one after the other.
After a successful verification of the installation, the newly installed application software can then be used.

For the update of an existing Software Cluster with existing Function Groups, the update strategy looks like this.

\image latex UpdateSequence.png "Update of an existing FunctionGroup and interaction of UCM with SM" width=14cm

As a first scenario, the following is currently planned:
- use the UpdatableFG with the updatable application as the software that shall be updated.
- UCM requests an update.
- after accepting the update request, State Management requests the Off state of UpdatableFG and Execution Management terminates the application.
- after updating by UCM, Execution Management shall reparse the Execution Manifests and get to know about the updated application.
- State Management requests the Verify Function Group state.
- after successful verification, UpdatableFG is set to state Running again.

Installation and removal of software from the system is a more involved scenario.
If new SoftwareClusters are added or existing SoftwareClusters are removed, a rewriting of the Machine Manifest might be necessary.
Additionally, the parsing of the Machine Manifest has to be repeated by both State Management and Execution Management, maybe requiring a reboot as well.
These two use cases are still under development and need to be detailed in future releases.
