Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Functional Cluster Execution Management for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations as the standard is defined by the specifications. Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

This implementation of Execution Management software provides a complete and well-documented reference implementation that is meant to be used in prototype projects as well as a basis for production-grade implementations. The main goal here was to provide proofs of concept for Execution Management features specified in the Execution Management specification of AUTOSAR Adaptive Platform. Optimization for memory consumption and speed have been considered, but they haven't played a major role in overall software design and implementation. More than that, no static or dynamic code analysis has been performed. Therefore, any series production project deriving from this implementation, will have to further satisfy the safety constraints described in the industry standards.

# Known limitations {#known_limitations}

The Execution Management implementation has some limitations. This chapter provides a documentation of all specifications and their current implementation status, also if functionality is not yet there or still deviates from the specifications.

- Machine and Execution Manifests are not yet fully utilized by the code.
    - The Machine Manifest is searched and parsed once during startup of the Machine. If any changes are applied to the Machine Manifest, a reboot of the Machine is needed in order to reparse the Machine Manifest.
    - The Exeuction Manifests are also searched and parsed during startup of the Machine. If Update and Configuration Management installs an update, it will request the Verify FunctionGroupState at some point. Before performing the actual switch, Execution Manager will reparse the Execution Manifests. However, a Verify request for MachineFG is not yet supported as the APD implementation currently does not support this.
    - The Machine Manifest is searched under ```rootPath + etc/system/machine_manifest.json``` file, whose path is currently hard-coded. The ```rootPath``` is handed over to Execution Manager as an argument.
    - Execution Manager searches for the manifest files relatively to the root directory, which is by default the system root path ("/"). Additionally, it scans the paths specified in ```rootPath + var/lib/apd_ucm/PROCESSES.json``` for Execution Manifests and binaries. Applications that are installed in other directories will not be recognized by Execution Manager and thus, can also not be started by it.

# Dependencies of Execution Management

## Dependencies on other Functional Clusters
Execution Management makes use of other Functional Clusters.
These are
- Log and Trace (ara::log),
- Adaptive Core (ara::core).

## Dependencies on other APD libraries
Execution Management makes use of code that is developed as shared code in the APD.
Currently, the manifestreader library (apd::manifestreader) is used for reading the Machine and Execution Manifests. Additionally, it uses the CRC library to check whether changes to Execution Manifest files have changed.

## Dependencies on other libraries
Execution Management uses Boost.Interprocess for interprocess communication in a test case. Additionally, Execution Management tests use GoogleTest. 

# Implemented spec items
This section shall provide an overview over the implementation status of Execution Management's spec items.

## Implemented spec items for chapter "Execution Management Responsibilities"
| Spec item                                                        |          Status |
| :--------------------------------------------------------------- | --------------: |
| SWS_EM_01030 Restriction of process creation right for Processes | not implemented |
| SWS_EM_02547 Obtain error information                            |     implemented |
| SWS_EM_02548 Create error information                            |     implemented |

## Implemented spec items for chapter "Process Lifecycle Management / Execution State"
| Spec item                                           |      Status |
| :-------------------------------------------------- | ----------: |
| SWS_EM_01401 Process Self Reporting                 | implemented |
| SWS_EM_01055 Initiation of Process termination      | implemented |
| SWS_EM_01314 Default value for terminationBehaviour | implemented |
| SWS_EM_01309 Unexpected Termination of a process    | implemented |
| SWS_EM_02243 Handling Execution State Running       | implemented |
| SWS_EM_01403 Reporting Non-reporting Process        | implemented |

## Implemented spec items for chapter "Process Lifecycle Management / Process States"
| Spec item                                                                                |                Status |
| :--------------------------------------------------------------------------------------- | --------------------: |
| SWS_EM_01002 Idle Process State                                                          |           implemented |
| SWS_EM_01003 Starting Process State                                                      |           implemented |
| SWS_EM_01004 Running Process State of Reporting Processes                                |           implemented |
| SWS_EM_01402 Implicit Running Process State                                              | partially implemented |
| SWS_EM_01404 Terminating Process State after Termination Request                         |           implemented |
| SWS_EM_01006 Terminated Process State                                                    |           implemented |
| SWS_EM_01210 Report “kRunning received event” to Platform Health Management              |       not implemented |
| SWS_EM_01211 Report “initiating process termination” event to Platform Health Management |       not implemented |
| SWS_EM_01212 Report “process terminated” event to Platform Health Management             |       not implemented |

## Implemented spec items for chapter "Process Lifecycle Management / Startup and Termination"
| Spec item                                                                                 |                 Status |
| :---------------------------------------------------------------------------------------- | ---------------------: |
| SWS_EM_CONSTR_01744 Definition of process state in the context of the ExecutionDependency | implemented in ara-gen |
| SWS_EM_CONSTR_00001 Modeling execution dependency for the Terminated state                | implemented in ara-gen |
| SWS_EM_01050 Start Dependent Processes                                                    |            implemented |
| SWS_EM_01051 Termination of Processes                                                     |            implemented |
| SWS_EM_01001 Execution Dependency error                                                   |            implemented |
| SWS_EM_01012 Process Argument Passing                                                     |            implemented |
| SWS_EM_01072 Process Argument Zero                                                        |            implemented |
| SWS_EM_01078 Process Arguments strings                                                    |            implemented |
| SWS_EM_02246 Process specific Environment Variables                                       |            implemented |
| SWS_EM_02247 Machine specific Environment Variables                                       |            implemented |
| SWS_EM_02249 Missing value from Environment Variable definition                           |            implemented |
| SWS_EM_02248 Environment Variables precedence                                             |            implemented |

## Implemented spec items for chapter "Process Lifecycle Management / Startup Sequence"
| Spec item                  |      Status |
| :------------------------- | ----------: |
| SWS_EM_01000 Startup order | implemented |

## Implemented spec items for chapter "State Management"
| Spec item                                                                                           |          Status |
| :-------------------------------------------------------------------------------------------------- | --------------: |
| SWS_EM_01032 Machine States configuration                                                           |     implemented |
| SWS_EM_02250 Machine State Startup                                                                  |     implemented |
| SWS_EM_01023 Self initiation of Machine State Startup transition                                    |     implemented |
| SWS_EM_02555 Failure in Machine State Startup transition                                            |     implemented |
| SWS_EM_02241 Machine State Startup Completion                                                       |     implemented |
| SWS_EM_02549 MachineFG.Off handling                                                                 |     implemented |
| SWS_EM_01033 Process start-up configuration                                                         |     implemented |
| SWS_EM_01110 Off States                                                                             |     implemented |
| SWS_EM_02298 Canceling ongoing state transition                                                     |     implemented |
| SWS_EM_02553 Rejecting a state transition to a state that the FG is already in                      |     implemented |
| SWS_EM_02554 Rejecting a state transition to a state that the FG is already transition to           |     implemented |
| SWS_EM_01060 State transition - termination behavior                                                |     implemented |
| SWS_EM_02251 State transition - restart behavior                                                    |     implemented |
| SWS_EM_01065 State transition - Process termination timeout monitoring                              |     implemented |
| SWS_EM_02255 State transition - Process termination timeout reaction                                |     implemented |
| SWS_EM_02258 State transition - Process termination timeout reporting                               |     implemented |
| SWS_EM_01066 State transition - start behavior                                                      |     implemented |
| SWS_EM_02253 State transition - Process start-up timeout monitoring                                 |     implemented |
| SWS_EM_02260 State transition - Process start-up timeout reaction                                   |     implemented |
| SWS_EM_02280 Effect on Execution Dependency                                                         |     implemented |
| SWS_EM_02310 State transition - process termination after start-up timeout reaction                 |     implemented |
| SWS_EM_02259 State transition - Process start-up timeout reporting                                  |     implemented |
| SWS_EM_02552 State transition - integrity or authenticity check failed                              | not implemented |
| SWS_EM_02312 Order of process start-up timeout reaction                                             |     implemented |
| SWS_EM_02245 Dependency resolution during state change                                              |     implemented |
| SWS_EM_01067 Actions on complete state transition                                                   |     implemented |
| SWS_EM_02313 Unexpected Termination of a starting process during Function Group State transition    |     implemented |
| SWS_EM_02314 Unexpected Termination of terminating processes during Function Group State transition |     implemented |
| SWS_EM_02297 StateClient usage restriction                                                          |     implemented |

## Implemented spec items for chapter "Deterministic Execution"
All spec items in this chapter are obsolete. There is no implementation foreseen.

## Implemented spec items for chapter "Resource Limitation"
| Spec item                             |          Status |
| :------------------------------------ | --------------: |
| SWS_EM_02102 Memory control           |     implemented |
| SWS_EM_02103 CPU usage control        |     implemented |
| SWS_EM_02104 Core affinity            |     implemented |
| SWS_EM_01014 Scheduling policy        |     implemented |
| SWS_EM_01041 Scheduling FIFO          |     implemented |
| SWS_EM_01042 Scheduling Round-Robin   |     implemented |
| SWS_EM_01043 Scheduling Other         |     implemented |
| SWS_EM_01015 Scheduling priority      |     implemented |
| SWS_EM_02106 ResourceGroup assignment |     implemented |
| SWS_EM_02108 Maximum memory usage     |     implemented |
| SWS_EM_02109 Process pre-mapping      | not implemented |

## Implemented spec items for chapter "Fault Tolerance"

| Spec item                                                 |      Status |
| :-------------------------------------------------------- | ----------: |
| SWS_EM_02032 On entry to Unrecoverable state              | implemented |
| SWS_EM_02033 after execution of pre-cleanup action        | implemented |
| SWS_EM_02034 after all processes managed by EM terminated | implemented |


## Implemented spec items for chapter "Security / Trusted Platform"
Currently, the APD does not support usage of a Trust Anchor, therefore almost all spec items cannot be implemented.

| Spec item                                                                              |          Status |
| :------------------------------------------------------------------------------------- | --------------: |
| SWS_EM_02299 Availability of a Trust Anchor                                            | not implemented |
| SWS_EM_02300 Integrity and Authenticity of Machine configuration                       |     implemented |
| SWS_EM_02301 Integrity and Authenticity of each Executable                             | not implemented |
| SWS_EM_02302 Integrity and Authenticity of shared objects                              | not implemented |
| SWS_EM_02303 Integrity and Authenticity of processed Execution Manifest configurations | not implemented |
| SWS_EM_02305 Failed authenticity checks                                                | not implemented |
| SWS_EM_02306 Launch Behavior Validation                                                |     implemented |
| SWS_EM_02307 Strict Mode - Execution manifest                                          | not implemented |
| SWS_EM_02308 Strict Mode - Service Instance manifests                                  | not implemented |
| SWS_EM_02309 Strict Mode - Executables                                                 | not implemented |
| SWS_EM_02400 Properties of IAM-configuration assigned to processes                     |     implemented |

## Implemented spec items for the public API / Type Definitions
| Spec item                                        |      Status |
| :----------------------------------------------- | ----------: |
| SWS_EM_02000 ExecutionState                      | implemented |
| SWS_EM_02201 ActivationReturnType                | implemented |
| SWS_EM_02541 Execution Error                     | implemented |
| SWS_EM_02544 ExecutionErrorEvent                 | implemented |
| SWS_EM_02545 ExecutionErrorEvent::executionError | implemented |
| SWS_EM_02546 ExecutionErrorEvent::functionGroup  | implemented |

## Implemented spec items for the ExecutionClient API
| Spec item                                          |      Status |
| :------------------------------------------------- | ----------: |
| SWS_EM_02001 ExecutionClient class                 | implemented |
| SWS_EM_02030 ExecutionClient::ExecutionClient      | implemented |
| SWS_EM_02002 ExecutionClient::~ExecutionClient     | implemented |
| SWS_EM_02003 ExecutionClient::ReportExecutionState | implemented |

## Implemented spec items for the DeterministicClient API
The API of the DeterministicClient is obsolete.

## Implemented spec items for the FunctionGroup and StateClient API
| Spec item                                                              |                Status |
| :--------------------------------------------------------------------- | --------------------: |
| SWS_EM_02263 FunctionGroup class                                       |           implemented |
| SWS_EM_02323 FunctionGroup::Create                                     |           implemented |
| SWS_EM_02321 FunctionGroup::FunctionGroup                              |           implemented |
| SWS_EM_02322 FunctionGroup::FunctionGroup (Copy Constructor)           |           implemented |
| SWS_EM_02328 FunctionGroup::FunctionGroup (Move Constructor)           |           implemented |
| SWS_EM_02327 FunctionGroup::operator= (Copy assignment operator)       |           implemented |
| SWS_EM_02329 FunctionGroup::operator= (Move assignment operator)       |           implemented |
| SWS_EM_02266 FunctionGroup::~FunctionGroup                             |           implemented |
| SWS_EM_02267 FunctionGroup::operator==                                 |           implemented |
| SWS_EM_02268 FunctionGroup::operator!=                                 |           implemented |
| SWS_EM_02269 FunctionGroupState class                                  |           implemented |
| SWS_EM_02326 FunctionGroupState::Create                                |           implemented |
| SWS_EM_02324 FunctionGroupState::FunctionGroupState                    |           implemented |
| SWS_EM_02325 FunctionGroupState::FunctionGroupState (copy constructor) |           implemented |
| SWS_EM_02331 FunctionGroupState::FunctionGroupState (move constructor) |           implemented |
| SWS_EM_02330 FunctionGroupState::operator= (copy assignment operator)  |           implemented |
| SWS_EM_02332 FunctionGroupState::operator= (move assignment operator)  |           implemented |
| SWS_EM_02272 FunctionGroupState::~FunctionGroupState                   |           implemented |
| SWS_EM_02273 FunctionGroupState::operator==                            |           implemented |
| SWS_EM_02274 FunctionGroupState::operator!=                            |           implemented |
| SWS_EM_02275 StateClient class                                         | partially implemented |
| SWS_EM_02276 StateClient::StateClient                                  |           implemented |
| SWS_EM_02277 StateClient::~StateClient                                 |           implemented |
| SWS_EM_02278 StateClient::SetState                                     | partially implemented |
| SWS_EM_02279 StateClient::GetInitialMachineStateTransitionResult       | partially implemented |
| SWS_EM_02542 StateClient::GetExecutionError                            |           implemented |
| SWS_EM_02543 Default value for ExecutionError                          |           implemented |

## Implemented spec items for Execution Management Errors
| Spec item                                      |      Status |
| :--------------------------------------------- | ----------: |
| SWS_EM_02281 Execution Management error codes  | implemented |
| SWS_EM_02282 ExecException class               | implemented |
| SWS_EM_02283 ExecException::ExecException      | implemented |
| SWS_EM_02290 GetExecErrorDomain                | implemented |
| SWS_EM_02291 MakeErrorCode                     | implemented |
| SWS_EM_02284 ExecErrorDomain class             | implemented |
| SWS_EM_02286 ExecErrorDomain::ExecErrorDomain  | implemented |
| SWS_EM_02287 ExecErrorDomain::Name             | implemented |
| SWS_EM_02292 ExecErrorDomain::Name return      | implemented |
| SWS_EM_02288 ExecErrorDomain::Message          | implemented |
| SWS_EM_02289 ExecErrorDomain::ThrowAsException | implemented |
