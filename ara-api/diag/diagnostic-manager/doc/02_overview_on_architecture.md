Overview on architecture {#overview_on_architecture}
====================================================

# Service Interface Design Considerations {#service_interface_design_considerations}

The following sections summarize design considerations about the service interface definition in the Diagnostic Management.

## Event Memory Management {#event_memory_management_service_interfaces}

The event memory management sub-cluster of the Diagnostic Management (DM) holds essential domain objects (DiagnosticEvents and DTCs) typically with high multiplicity value.
These objects shall be accessible and also observable for the Adaptive Application (AA) via middleware.
Defining service interfaces for that purpose is not obvious and therefore several use cases shall be thoroughly analyzed.
The following paragraphs enumerate issues FT-DIA faced during discussions and aim to summarize along which considerations the current status of service interfaces has been reached.

### Instance per Configured DiagnosticEvent {#instance_per_configured_diagnosticEvent}

The most obvious approach for defining DiagnosticEvent related service interfaces is to create them in the scope of a single event and provide an instance per configured DiagnosticEvent.
This however might cause severe performance issues in the middleware during service discovery due to the enormous number of parallel connections.
The fear of this performance penalty resulted in other proposals: some of which are completely ruled out, but some are left open for future consideration.
For simplicity's sake and in order to rely on only already available middleware technology, the most obvious approach is planned to be used: Service interfaces shall be designed to be instantiated for every configured DiagnosticEvent.
The most important arguments for this are the severe impact of all the other approaches on complexity, sometimes even on usability or feasibility.
And since the fear of performance issues is not proven by measurements, it makes sense to go into this direction.

### Fixed vs. Configuration-dependent Interface Definitions for Notifications {#fixed_vs_configuration_dependent_interface}

DM offers notifications about internal transitions: interested parties are informed about status byte changes and monitor re-initialization for DiagnosticEvents.
One idea for decreasing service discovery needs is not to provide dedicated interfaces for these transitions, but instantiate one single configuration-dependent service interface.
This interface would contain so many SOME/IP events or fields as many DiagnosticEvents are present in the configuration.
On one side this decreases the number of interfaces, but on the other side causes severe configuration issues.
The configuration-dependent interface depends on the superset of all configured AAs with diagnostic error management impact.
That would mean that by using a common SI, all AAs would depend on each other and therefore, this approach is ruled out.

### Using General Interfaces {#using_general_interfaces}

Another idea for decreasing the number of instances is to use general interface definitions for manipulating DiagnosticEvents.
General interfaces consist of methods containing DiagnosticEvent identifiers on their argument list determining which object a request is related to.
Since there is no such thing as a free lunch, this solution also generates a problem to be solved on the application
or middleware side.
Identifiers are derived from the DM configuration and need to be available for AA enabling the correct usage of the services provided by DM.
There are different approaches how this could be technically solved.
One of these is to create an additional layer between the application and the middleware being aware of event identifiers and ensuring transparency for both the middleware and the application.
Since such layers are currently not supported, this approach is not realized.

### Notifications Triggered by Mass Operations {#notifications_triggered_by_mass_operations}

Some external triggers on DM might cause a burst of notifications (for example after executing the UDS request clearAll, status byte change notifications shall be published for most of the configured DiagnosticEvents).
In case of such mass operations (and provided that general interfaces are used) notifications shall not be sent out separately, but one single notification event shall be published with a vector containing the notification information for all relevant objects.
Since currently no general interfaces are used, this approach is not supported.

### Separating Manipulation from Notifications {#separating_manipulation_from_notifications}

According to the currently used approach, besides using interfaces being relevant for one single DiagnosticEvent, also operations for manipulating purposes are separated from notification SOME/IP events and fields.
Logically the triggering of DiagnosticEvent related changes is not connected to the observation of DM-internal status transitions.

### DiagnosticEvent summary {#DiagnosticEvent_summary}

Currently for each configured event a DiagnosticEvent SI is instantiated.
This enables setting event status and on demand manipulating events.

### Notification about Event-related Data Changes {#notification_about_event_related_data_changes}

In some cases AA needs to be notified about changes of the event related data.
In the classic AUTOSAR platform, besides being notified, SWCs have the possibility to read the updated freeze frame records.
In the adaptive world it would be practical to put notification and read function together by defining a SOME/IP event containing the updated freeze frame record.
In order to rule the complexity caused by the N:1 mapping between DiagnosticEvents and DTCs (event combination feature), freeze frame information shall be available on a per DTC basis contrary to the interface defined in the classic platform (GetEventFreezeFrameData returns freeze frame for an event).
The use-case for providing information to the AA about DTC-related data is not clarified.
Since the granularity of data description can be different for different use cases (providing the whole freeze frame or providing data per DID), C++ interfaces are planned to be used (plugin interface concept) ensuring the application specific access to the stored data.

### Exceptions {#service_interface_design_exceptions}

The updated metamodel provides the possibility to define ExtendedApplicationErrors to service interfaces.
Considering the language-binding, this results in the usage of C++ exceptions.
The current design does use this option only partially.
The rationale is: all the methods of service interfaces are based on provided C/S operations from the classical platform having only one possible error: E_NOT_OK.
That means the operations are typically expected to be successfully run, no expected errors are foreseen.
An error can only happen due to configuration, integration problems or programming errors.
Transforming this to adaptive: service interface definitions do not prescribe the usage of 'checked' exceptions, since they are not foreseen.
However 'unchecked' exceptions might be thrown, which is implementation specific.
The client using DM event memory management related services is not forced to catch exceptions, unexpected errors can be handled on an arbitrary level.

### Clearing DTCs by the Application {#clearing_DTCs_by_the_application}

The ISO 14229 UDS standard so far has not provided the ability to clear DTCs located in other memory origins than the primary.
However the problem was solved by running specific routines and clearing DTCs located in the secondary or any user defined memory from application side, which was supported by the classic C/S interface ClearDTC.
Since the update of 0x14 ClearDiagnosticInformation UDS service is in progress with options to determine the memory origin to be cleared, we are not forced any more to clear DTCs by the application.
As soon as the updated UDS specification is published, the ClearDTC service interface shall be removed.

# Design approach / Design principles {#design_approach}

The Adaptive Autosar Diagnostic Manager is the equivalent of the Diagnostic Stack in Classic Autosar (DCM & DEM).
Besides a common base, the implementation splits accordingly into a DCM and a DEM subcomponent (see the following class diagram of DiagnosticManager).
The following subsections give an overview on the design of these parts.
In contrast to Classic Autosar, the interface between DCM and DEM subcomponents is not described in the specification document of the Diagnostic Manager.
The Diagnostic Manager is designed to support various extensions of its functionality.
Even some of its built-in functionality can be replaced by external components.
For this purpose, the Diagnostic Manager provides an interface whose implementation is equally called a *Plugin* or a *Mediator Component*.
Finally, the last section describes the implementation of Service Interfaces which is a topic of cross-cutting concerns.

\image latex class_diagram_dm.png "Class diagram: DiagnosticManager" width=16.5cm
\image html class_diagram_dm.png "Class diagram: DiagnosticManager"

\image latex class_diagram_dcm.png "Class diagram: DiagnosticCommunicationManager" width=16.5cm
\image html class_diagram_dcm.png "Class diagram: DiagnosticCommunicationManager"

## Common {#common_design}

The common base for the Diagnostic Manager is the singleton instance of ara::diag::RuntimeDM which provides methods for initialization, running and shutdown of the Diagnostic Manager as an Adaptive Application.
As member variables, RuntimeDM maintains instances of ara::diag::dcm::DCM and ara::diag::dem::DEM, as well as ara::diag::common::WrappedDiagnosticManagerPluginFactory.
The latter is responsible for extensions to the Diagnostic Manager.

The Diagnostic Manager is configurable via a json-file named *dm_config.json* which is located in the *etc* folder of the project.
This configuration file is loaded by RuntimeDM and is used for initialization of the DCM, DEM and PluginFactory.

The DCM and DEM both implement the common base class ara::diag::common::DiagnosticManager which provides common lifecycle management methods.
The execution of DCM and DEM subcomponents is triggered by RuntimeDM, where each is running in a separate thread.

### Internal interfaces of DM {#internalinterfaces}

Several diagnostics tasks require communication between the subcomponents DCM and DEM, so e.g. in order to store snapshot records the DEM requests data provided by the DCM.
Therefore, each component provides an interface to the other component, see ara::diag::dcm::DCMInterface and ara::diag::dem::DEMInterface.
In order to get access to these methods, each component stores a reference to the implementation of the interface associated to other component.

## DCM {#dcm_design}

The DCM currently is subdivided into two parts: The *Core* that implements network communication and UDS and the *Plugins* that implement the actual processing of Diagnostic Requests.

### Internal interface of DCM

The method ara::diag::dcm::DCMInterface::GetReadDidHandler provides an ara::diag::dcm::service::DidHandler associated to a given DataIdentifier.
With this the requester (in our context this is the DEM subcomponent) is able to decide on his own when and how to trigger the collection of DID data by calling ara::diag::dcm::service::DidHandler::HandleReadDid method
synchronously or asynchronously.

### DCM Core Features

In overview, the DCM Core supports the following functionality:

* DoIP (for UDS and CANoe)
* UDS decoding
* Session Handling
  * S3 Timer
  * ara::diag::dcm::service::SessionControl
  * ara::diag::dcm::service::TesterPresent
* ResponsePending
  * P2 Timer
* Base Implementation of diagnostic Services
  * ara::diag::dcm::service::ReadDid
  * ara::diag::dcm::service::WriteDid
  * ara::diag::dcm::service::RoutineService
* Plugin Architecture to support additional Diagnostic Services

In the following, we will explain selected features in more detail.

#### Network Communication

Currently, the DCM supports communication via DoIP only.
It contains a minimal DoIP implementation that is geared towards enabling transmitting UDS messages via DoIP.
While the handling of DoIP DiagnosticMessages is fully-featured, processing other messages is done in a very limited way.
The DM will also respond to any RoutingActivationRequest with a hardcoded RoutingActivationResponse.
The TCP socket of the DM is always open, regardless of RoutingActivation.

For information on how to extend the DoIP communication capabilities or how to extend the DM with support for additional network protocols,
see [Adding new Network Communication Capabilities](@ref extendnetwork).

#### Diagnostic Service Handling

The DM Core is responsible for decoding a message received over the network to a UDS Message.
For further handling, the DM uses the UDS Service Identifier (SID) to find a ara::diag::dcm::service::ServiceProcessorWithSid instance that was configured to handle this SID.
For some diagnostic services defined in the UDS standard, the DM core provides Service Processor implementations:

* ara::diag::dcm::service::SessionControl
* ara::diag::dcm::service::ReadDid
* ara::diag::dcm::service::WriteDid
* ara::diag::dcm::service::RoutineService
* ara::diag::dcm::service::TesterPresent

Note that either of these can be replaced with a custom implementation [provided by a plugin](@ref extendserviceprocessing).

The implementation of SessionControl and TesterPresent can be used as is.
However, ReadDid, WriteDid, and RoutineService can be extended further.
For each of the services implemented by these service processors, the UDS message contains one or more identifiers (Data Identifier, Routine Identifier) that specify, e.g., an application port to contact for executing this diagnostic request in part or in full.
When a UDS message for one of these services is received, the respective Service Processor uses an internal lookup table to find a handler instance (ara::diag::dcm::service::DidHandler or ara::diag::dcm::service::RoutineHandler, respectively) which then knows how to, e.g., read the data for a given Data Identifier.
These handlers can then use IPC technology (e.g., ARA::COM) to communicate to other processes in order to satisfy the diagnostic request.

The DM Core does not offer any handler implementation.
Any handler implementation must be [provided by a plugin](@ref extendserviceprocessing).
Note that there is still work going on to provide a general-purpose ARA::COM Plugin.

## DEM {#dem_design}

The DEM implements the handling of Diagnostic events, binding of DTCs to them and the handling of the DTC status. DTC's and their implying Freeze Frames are stored in a file on the filesystem. The path of a DTC can be configured. In the point of time when the Freeze Frame content is collected, the DM triggers a read of the associated DID's through the DCM Interface and writes it to the related file.
A different debouncing algorithm can be allocated to each Diagnostic Event and processed separately.
Additionally, Diagnostic Events support aging features where the related DTC content will also be cleared.

## Service Interfaces {#service_interfaces}

Service Interfaces currently do not match those described in the SWS.
The mismatched/missing interfaces are described to the best of our current ability in the Limitations/Deviations chapter.

# Used OSS components {#used_oss_components}

This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS                            | Version          | Explanation                  | Binding                                                | License                      | License Version      |
| :----------------------------- | :--------------- | :--------------------------- | :----------------------------------------------------- | :--------------------------- | :------------------- |
| Boost                          | 1.58.0           | Property Tree Implementation | static library                                         | BSL-1.0                      | 1.0                  |
| GTest/GMock                    | 1.8.0            | SDE (Unit Testing)           | static library                                         | BSD-3-Clause                 | NA                   |
| CodeCoverage.cmake             | NA               | SDE (incorporate code coverage metrics into CMake build system) | Configuration       | BSD-3-Clause                 | NA                   |


