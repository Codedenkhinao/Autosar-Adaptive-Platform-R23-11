Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Functional Cluster Diagnostics for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations as the standard is defined by the specifications.
Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

This implementation of Diagnostic Management software provides a reference implementation that is meant to be used in prototype projects as well as to provide a basis for production-grade implementations.
The main goal here was to provide proof of concepts for Diagnostic Management features specified in the Diagnostic Management specification of AUTOSAR Adaptive.
Optimization for memory consumption and speed have been considered but they haven't played a major role in overall software design and implementation.
Furthermore, no static or dynamic code analysis has been performed.
Therefore, any series production project deriving from this implementation will have to further fulfill the safety constraints described in the industry standards.

As a service component of the Adaptive Platform, the implementation of Diagnostic Management is subject to dependencies on Execution and Communication Management.

# Known limitations {#known_limitations}

Limitations of the Demonstrator implementation of the Functional Cluster Diagnostics.

 - Not all of the SWS_DM requirements are (fully) implemented and are listed below:
 |SWS_DM req | Comment|
 |-----------|--------|
 | SWS_DM_00005 | DoIP is supported but not fully implemented. A minimum set of DoIP services are implemented in order to enable communication via DoIP with external testing tools. |
 | SWS_DM_00011 | DM implementation only supports pseudo parallel client concept. |
 | SWS_DM_00012 | Variant B is not implemented. For Variant A, see ara::diag::dcm::connection::DoIpHandler::UdpHandler. |
 | SWS_DM_00042 | No support for cancellation at interface ara::diag::common:IDiagnosticManagerPluginFactory. |
 | SWS_DM_00047 | Security Levels are currently not implemented. |
 | SWS_DM_00049 | Silent refusal not implemented, BusyRepeatRequest is returned (see ara::diag::dcm::conversation::Conversation::HandleMessage). |
 | SWS_DM_00051, SWS_DM_00052, SWS_DM_00180, SWS_DM_00182, SWS_DM_00183, SWS_DM_00184, SWS_DM_00185 | Protocol Priorities are not implemented. Requests are queued in order of arrival. |
 | SWS_DM_00061, SWS_DM_00062, SWS_DM_00063, SWS_DM_00247, SWS_DM_00370, SWS_DM_00247, SWS_DM_00371, SWS_DM_00372, SWS_DM_003713, SWS_DM_00374 | Service 0x19 ReadDTCInformation only partly implemented. |
 | SWS_DM_00103 | Security Access Permission checks are not implemented. |
 | SWS_DM_00104, SWS_DM_00127 | Not all mentioned UDS Services are implemented. Internal Service Processors are placed within ara::diag::dcm::service. |
 | SWS_DM_00106, SWS_DM_00108 | Implementation does not provide ServiceInterfaces but provides interface ara::diag::dcm::service::IServiceValidation. |
 | SWS_DM_00112 | Environmental Conditions not configurable, hence check not implemented. |
 | SWS_DM_00163 | Currently only a 1:1 mapping between events and dtcs is supported. |
 | SWS_DM_00174 | Handler for ActiveDiagnosticSessionDataIdentifier not implemented. |
 | SWS_DM_00177, SWS_DM_00190 | Handling of ApplicationErrors raised by DidHandler not implemented. |
 | SWS_DM_00193, SWS_DM_00194, SWS_DM_00195 | Requirements regarding user-defined fault memory as part of 0x14 ClearDiagnosticInformation are not implemented, because the demonstrator does not support user-defined fault memory. |
 | SWS_DM_00236, SWS_DM_00249, SWS_DM_00250, SWS_DM_00270, SWS_DM_00271, SWS_DM_00172 | Service 0x27 SecurityAccess not implemented. |
 | SWS_DM_00070, SWS_DM_00071, SWS_DM_00037, SWS_DM_00379 | DiagnosticMonitor related requirements that have not been implemented yet (because related code is not yet implemented). |

 - There are the following limitations in aspect of the API of the DiagnosticManager:
 | Interface | Limitations |
 |-----------|--------|
 | DiagnosticProtocol | Extended Status, Indentifier and Status not implemented. |
 | SecurityAccess | Not implemented at all. |
 | StorageCondition | Not implemented at all. |
 | Indicator | Not implemented at all. |
 | DataElement | Not implemented at all. |

 - For externally handled UDS Services tracing of associated requirements is not possible. This applies to the following SWS_DM requirements:
 |SWS_DM req | UDS Service |
 |-----------|--------|
 | SWS_DM_00129, SWS_DM_00130 | Services related to addressAndLengthFormatIdentifier. |
 | SWS_DM_00234, SWS_DM_00235, SWS_DM_00268, SWS_DM_00269 | Service 0x11 ECUReset. |
 | SWS_DM_00140, SWS_DM_00251, SWS_DM_00252, SWS_DM_00197, SWS_DM_00198, SWS_DM_00199 | Service 0x28 CommunicationControl. |
 | SWS_DM_00128, SWS_DM_00131 | Service 0x34 RequestDownload. |
 | SWS_DM_00134, SWS_DM_00136 | Service 0x35 RequestUpload. |
 | SWS_DM_00137, SWS_DM_00138, SWS_DM_00139 | Service 0x36 TransferData. |
 | SWS_DM_00141, SWS_DM_00142, SWS_DM_00143 | Service 0x37 RequestTransferExit. |

# Deviations from specification {#spec_deviations}

 - There are the following deviations in aspect of the API of the DiagnosticManager:
 | Interface | Deviations |
 |-----------|--------|
 | DiagnosticProtocol | CancelProtocol(): at least name change required. |
 | GenericUDSService | Renaming still open. |
 | ServiceValidation | Validate(): changes in parameters open according to new proposal required. |
 | ServiceValidation | Confirmation(): changes in parameters open according to new proposal required. |
 | DataIdentifier | Read(): PossibleApplicationErrors is still missing. |
 | DataIdentifier | Write(): PossibleApplicationErrors is still missing. |
 | RoutineService | Start(): MetaInfo parameter and PossibleApplicationErrors are still missing. |
 | RoutineService | Stop(): MetaInfo parameter and PossibleApplicationErrors are still missing. |
 | RoutineService | RequestResult(): MetaInfo parameter and PossibleApplicationErrors are still missing. |
 | DTCInformation | Implementation must be adapted to SWS. |
 | EnableCondition | Implementation must be adapted to SWS. |
 | OperationCycle | Implementation must be adapted to SWS. |
 | DTC | Implementation does not use three-byte values for the dtcValue_ field |
 | ReadDTCInformation | Uses 4byte dtcValue_ for responses instead of high, middle and low byte structure (see above) |
 | ReadDTCInformation | Uses 4byte DTC count instead of 2 byte as specified by UDS, cuts off the upper two bytes |
 | ReadDTCInformation | No support for "DTCStatusAvailabilityMask" as specified in ISO throughout the whole demonstrator code |
