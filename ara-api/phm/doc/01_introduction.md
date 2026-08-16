Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the functional cluster Platform Health Management for AUTOSAR's Adaptive Platform Demonstrator (APD).

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations as the standard is defined by the specifications. Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

This implementation of Platform Health Management software provides a complete and well-documented reference implementation that is meant to be used in prototype projects as well as a basis for production-grade implementations. The main goal for development of the Platform Health Management demonstrator code is to provide a proof of concept for Platform Health Management features specified in AUTOSAR Adaptive Platform. Optimization for memory consumption and speed have been considered but they haven't played a major role in overall software design and implementation. Furthermore, no static or dynamic code analysis has been performed. Therefore, any series production project deriving from this implementation will have to further fulfill the safety constraints described in the industry standards.


# Known limitations {#known_limitations}

Limitations of the demonstrator implementation of the functional cluster.

- Not all of the SWS requirements are implemented and they are listed here:

| Spec item                                                                 | Implementation status  |
|---------------------------------------------------------------------------|------------------------|
| SWS_PHM_00100 Scope of Global Supervision                                 | implemented.           |
| SWS_PHM_01227 Consistency of Checkpoint Identifier                        | not implemented.       |
| SWS_PHM_01228 Reporting of undefined Checkpoint Identifier                | not implemented.       |
| SWS_PHM_01229 Restricted access on reporting of Checkpoints               | not implemented.       |
| SWS_PHM_00240 Supervisions on termination of process                      | not implemented.       |
| SWS_PHM_00241 Supervisions on Start of Process                            | not implemented.       |
| SWS_PHM_00244 NoSupervision on Start of Process                           | not implemented.       |
| SWS_PHM_00242 Supervisions on Restart of Process                          | not implemented.       |
| SWS_PHM_00243 Continuation of Supervisions                                | not implemented.       |
| SWS_PHM_00245 Continuation of NoSupervision (Supervision Exclusion)       | not implemented.       |
| SWS_PHM_01005 Namespace of generated header files for a Supervised Entity | implemented.           |
| SWS_PHM_01020 Folder structure for Supervised Entity files                | implemented.           |
| SWS_PHM_01002 Generated header files for Supervised Entitys               | implemented.           |
| SWS_PHM_01113 Namespace of generated header files for a Health Channel    | implemented.           |
| SWS_PHM_01114 Folder structure for Health Channel files                   | implemented.           |
| SWS_PHM_01115 Generated header files for Health Channels                  | implemented.           |
| SWS_PHM_00424 Enumeration for Supervised Entity                           | implemented.           |
| SWS_PHM_00425 Definition of enumerators of Supervised Entitys             | implemented.           |
| SWS_PHM_00426 Namespace for Checkpoints                                   | implemented.           | 
| SWS_PHM_01118 Enumeration for Health Channel                              | implemented.           |
| SWS_PHM_01119 Definition of enumerators of Health Channels                | implemented.           |
| SWS_PHM_01129 Namespace for  Health Channel                               | implemented.           |
| SWS_PHM_01136 LocalSupervisionStatus                                      | partially implemented. |
| SWS_PHM_01137 GlobalSupervisionStatus                                     | partially implemented. |
| SWS_PHM_01132 SupervisedEntity                                            | implemented.           |
| SWS_PHM_01123 SupervisedEntity::SupervisedEntity                          | implemented.           |
| SWS_PHM_01212 SupervisedEntity::SupervisedEntity(Copy Constructor)        | implemented.           |
| SWS_PHM_01214 SupervisedEntity::SupervisedEntity(Move Constructor)        | implemented.           |
| SWS_PHM_01127 SupervisedEntity::ReportCheckpoint                          | implemented.           |
| SWS_PHM_01211 SupervisedEntity::~SupervisedEntity                         | implemented.           |
| SWS_PHM_01213 SupervisedEntity::Operator=(Copy assignment operator)       | implemented.           |
| SWS_PHM_01215 SupervisedEntity::Operator=(Move assignment operator)       | implemented.           |
| SWS_PHM_01122 HealthChannel                                               | implemented.           |
| SWS_PHM_00457 HealthChannel::HealthChannel                                | implemented.           |
| SWS_PHM_01222 HealthChannel::HealthChannel(Copy Constructor)              | implemented.           |
| SWS_PHM_01224 HealthChannel::HealthChannel(Move Constructor)              | implemented.           |
| SWS_PHM_01128 HealthChannel::ReportHealthStatus                           | implemented.           |
| SWS_PHM_01221 HealthChannel::~HealthChannel                               | implemented.           |
| SWS_PHM_01223 HealthChannel::Operator=(Copy assignment operator)          | implemented.           |
| SWS_PHM_01225 HealthChannel::Operator=(Move assignment operator)          | implemented.           |
| SWS_PHM_01138 TypeOfSupervision                                           | not implemented.       |
| SWS_PHM_01140 RecoveryAction                                              | not implemented.       |
| SWS_PHM_01141 RecoveryAction::RecoveryAction                              | not implemented.       |
| SWS_PHM_01149 RecoveryAction::RecoveryAction(Move Constructor)            | not implemented.       |
| SWS_PHM_01150 RecoveryAction::RecoveryAction(Copy Constructor)            | not implemented.       |
| SWS_PHM_01151 RecoveryAction::Operator=(Move assignment operator)         | not implemented.       |
| SWS_PHM_01152 RecoveryAction::Operator=(Copy assignment operator)         | not implemented.       |
| SWS_PHM_01145 RecoveryAction::~RecoveryAction                             | not implemented.       |
| SWS_PHM_01142 RecoveryAction::RecoveryHandler                             | not implemented.       |
| SWS_PHM_01143 RecoveryAction::Offer                                       | not implemented.       |
| SWS_PHM_01144 RecoveryAction::StopOffer                                   | not implemented.       |
| SWS_PHM_01146 RecoveryAction::GetGlobalSupervisionStatus                  | not implemented.       |
| SWS_PHM_00101 Notification to State Management due to Supervision failure | not implemented.       |
| SWS_PHM_00104 Reaction on timeout for notification to State Managemen     | not implemented.       |
| SWS_PHM_01147 Enable handler                                              | not implemented.       |
| SWS_PHM_01148 Disable handler                                             | not implemented.       |
