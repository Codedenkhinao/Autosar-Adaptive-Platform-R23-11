Introduction {#introduction}
============================

This document describes the implementation of the State Management Functional Cluster for AUTOSAR's Adaptive Platform Demonstrator.

State Management plays a crucial role in the Adaptive Platform. It controls the state of applications as well as the Platform itself. State Management decides to switch the states of specific Function Groups or the MachineFG by using the ```StateClient``` API of Execution Management. It is also responsible to coordinate with Update and Configuration Management for updates, additions or removal of SoftwareClusters and the contained Function Groups. During an update session, State Management shall prevent the Shutdown of the Platform. The same holds for an ongoing diagnostic session.

Although State Management is such a central part of AUTOSAR's Adaptive Platform, it is highly project specific and not part of a regular stack. The specifications only standardize a couple of Service Interfaces and the basic behavior of State Management. Since additional logic must be added in a fully functional State Manager, the implementation is split into an AUTOSAR-specified and an APD part to illustrate this more clearly. As State Management is connected to many other Functional Clusters and applications, information about State Management's behavior and supported use cases are also contained in the respective documents.

The other Functional Cluster's that interact with State Management are
- Execution Management
- Platform Health Management
- Diagnostic Management
- Update and Configuration Management
- Network Management

Additionally, State Management uses ```ara::com``` for communication purposes.


This overview shows that although State Management is highly project specific, AUTOSAR's Adaptive Platform Demonstrator needs to contain a working sample implementation of the Functional Cluster State Management as well. A sample implementation of State Management is also required by the Functional Clusters listed above to allow them to validate their specifications and use cases.

The Demonstrator's State Management shall serve as a prototypical implementation and demonstrate how different use cases and scenarios can be realized on the AUTOSAR Adaptive Platform. The design decisions laid out here will probably not apply to other project's implementation of State Management. Nevertheless, the Demonstrator's implementation shall contribute to a better understanding of the specifications and demonstrate the validity of the specifications.


This document provides a summary about the implementation of AUTOSAR's Adaptive Platform Demonstrator's State Management. The next section provides the list of spec items and gives details about their current implementation status. After that, an architectural overview over State Management and its connection to other Functional Clusters will be given. The chapter \ref design_approach describes the basic design decisions and the use cases that the Demonstrator's State Management implementation shall support. The chapter \ref implementation_details lists the details and assumptions behind the State Management implementation.


# Implemented spec items and known limitations {#known_limitations}

This section lists all spec items of the SWS_StateManagement and gives an overview whether or not the spec items are implemented. The last section describes known limitations and the implementation's deviations from the specifications.

## Spec items for Section State Management Responsibilities
| Spec item                                       |          Status |
| :---------------------------------------------- | --------------: |
| SWS_SM_00001 Available Function Group (states)  |     implemented |
| SWS_SM_00005 Function Group Calibration Support |     implemented |
| SWS_SM_00006 Function Group Calibration Support |     implemented |

## Spec items for Section State Management and Adaptive (Platform) Applications
| Spec item                              |                Status |
| :------------------------------------- | --------------------: |
| SWS_SM_00020 InternalState Propagation | partially implemented |
| SWS_SM_00021 InternalState Influence   | partially implemented |


## Spec items for Section Interaction with Adaptive Diagnostics
| Spec item                                               |          Status |
| :------------------------------------------------------ | --------------: |
| SWS_SM_00101 Diagnostic Reset                           | not implemented |
| SWS_SM_00106 Enabling of rapid shutdown                 | not implemented |
| SWS_SM_00107 Disabling of rapid shutdown                | not implemented |


## Spec items for Section Interaction with Update and Configuration Management
| Spec item                                           |                Status |
| :-------------------------------------------------- | --------------------: |
| SWS_SM_00203 Start update session                   | partially implemented |
| SWS_SM_00209 Preventing multiple update sessions    | partially implemented |
| SWS_SM_00204 Persist session status                 |       not implemented |
| SWS_SM_00202 Reset Execution                        | partially implemented |
| SWS_SM_00205 Stop update session                    | partially implemented |
| SWS_SM_00206 prepare update                         | partially implemented |
| SWS_SM_00207 prepare verify                         | partially implemented |
| SWS_SM_00208 prepare rollback                       | partially implemented |

## Spec items for Section Interaction with Network Management
| Spec item                                        |          Status |
| :----------------------------------------------- | --------------: |
| SWS_SM_00300 NetworkHandle Configuration         | not implemented |
| SWS_SM_00301 NetworkHandle Registration          | not implemented |
| SWS_SM_00302 NetworkHandle to FunctionGroupState | not implemented |
| SWS_SM_00303 FunctionGroupState to NetworkHandle | not implemented |
| SWS_SM_00304 Network Afterrun                    | not implemented |

## Spec items for Section Interaction with Execution Management
| Spec item                                        |          Status |
| :----------------------------------------------- | --------------: |
| SWS_SM_00400 Execution Management                |     implemented |
| SWS_SM_00401 Execution Management Results        |     implemented |

## Spec items for Section State Management in a virtualized/hierarchical environment
| Spec item                                                             |          Status |
| :-------------------------------------------------------------------- | --------------: |
| SWS_SM_00500 Virtualized/hierarchical State Management                | not implemented |
| SWS_SM_00501 Virtualized/hierarchical State Management internal State | not implemented |

## Spec items for Section Configuration
| Spec item                                         |      Status |
| :-------------------------------------------------| ----------: |
| SWS_SM_CONSTR_00001 Existence of State Management | implemented |

## Spec items for Section StateManagement StateMachine
The entire state machine functionality is not yet implemented in the APD.

| Spec item                                                                                     |          Status |
| :-------------------------------------------------------------------------------------------- | --------------: |
| constr_SWS_SM_00010 ActionItems in initial StateMachine State                                 | not implemented |
| SWS_SM_00600 StateMachine service interface                                                   | not implemented |
| constr_SWS_SM_00011 Function Group States referenced in the final state of a StateMachine     | not implemented |
| constr_SWS_SM_00012 Stop running StateMachines in the final state of a StateMachine           | not implemented |
| constr_SWS_SM_00013 Function Group shall only be controlled by single StateMachine            | not implemented |
| constr_SWS_SM_00014 Handling of non-mapped ExecutionError                                     | not implemented |
| SWS_SM_00601 StateMachine error notification reaction                                         | not implemented |
| SWS_SM_00602 StateMachine ErrorRecoveryOngoing flag reset                                     | not implemented |
| SWS_SM_00603 StateMachine service interface RequestState - not allowed transition             | not implemented |
| SWS_SM_00604 StateMachine service interface RequestState - invalid transition                 | not implemented |
| SWS_SM_00605 StateMachine service interface RequestState - recovery ongoing                   | not implemented |
| SWS_SM_00606 Canceling ongoing state transition of StateMachine                               | not implemented |
| SWS_SM_00607 StateMachine transition execution                                                | not implemented |
| SWS_SM_00608 ActionListItem - Function Group State                                            | not implemented |
| SWS_SM_00609 ActionList processing order                                                      | not implemented |
| SWS_SM_00610 processing SYNC ActionListItem                                                   | not implemented |
| SWS_SM_00611 processing ActionListItem                                                        | not implemented |
| constr_SWS_SM_00015 Completeness of controlled Function Groups                                | not implemented |
| constr_SWS_SM_00016 Completeness of controlled StateMachines                                  | not implemented |
| SWS_SM_00612 ActionListItem "Start StateMachine" processing                                   | not implemented |
| SWS_SM_00613 ActionListItem "Start StateMachine" processing - StateMachine is already running | not implemented |
| SWS_SM_00614 ActionListItem "Stop StateMachine" processing                                    | not implemented |
| SWS_SM_00615 ActionListItem "Stop StateMachine" processing - StateMachine is not running      | not implemented |
| SWS_SM_00616 Notifier value during StateMachine State transition                              | not implemented |
| SWS_SM_00617 Notifier value after StateMachine State transition                               | not implemented |

## Realized Type definitions
| Spec item                                      |                Status |
| :--------------------------------------------- | --------------------: |
| SWS_SM_91011 PowerModeMsg                      |       not implemented |
| SWS_SM_91012 PowerModeRespMsg                  |       not implemented |
| SWS_SM_91013 DiagnosticResetMsg                |       not implemented |
| SWS_SM_91014 DiagnosticResetRespMsg            |       not implemented |
| SWS_SM_91018 FunctionGroupList                 |           implemented |
| SWS_SM_91019 FunctionGroupNameType             | partially implemented |
| SWS_SM_91023 TransitionRequestType             |       not implemented |

## Realized Provided Service Interfaces
| Spec item                              |          Status |
| :------------------------------------- | --------------: |
| SWS_SM_91001 TriggerIn_{State}         |     implemented |
| SWS_SM_91007 TriggerIn_{StateGroup}    |     implemented |
| SWS_SM_91002 TriggerOut_{State}        |     implemented |
| SWS_SM_91008 TriggerOut_{StateGroup}   |     implemented |
| SWS_SM_91003 TriggerInOut_{State}      |     implemented |
| SWS_SM_91007 TriggerInOut_{StateGroup} |     implemented |
| SWS_SM_91016 UpdateRequest             |     implemented |
| SWS_SM_91017 Update Request            | not implemented |
| SWS_SM_91020 PowerMode                 | not implemented |
| SWS_SM_91015 DiagnosticReset           | not implemented |
| SWS_SM_91021 StateMachineService       | not implemented |
| SWS_SM_91022 StateMachineService       | not implemented |

## Realized Required Service Interfaces
| Spec item                                 |          Status |
| :---------------------------------------- | --------------: |
| SWS_SM_91004 NetworkState_{NetworkHandle} | not implemented |

## Realized Application Errors
| Spec item                             |                Status |
| :------------------------------------ | --------------------: |
| SWS_SM_91010 Application Error Domain | partially implemented |


# Known limitations and deviations
As the current implementation of the Functional Cluster State Management covers only very basic functionality, the current implementation cannot yet serve as a prototypical realization of State Management.


# Architectural overview
State Management has interfaces to various components inside and outside of the Adaptive Platform. For now, the interfaces with respect to Platform Health Management, Execution Management, Update and Configuration Management and to Applications are part of the Demonstrator implementation of State Management. The architectural overview is displayed in the following figure.

\image latex StateManagementClassDiagram.png "Architectural overview over State Management and its interfaces for the Demonstrator" width=14cm

