Introduction {#introduction}
============================

[TOC]

This document describes the design (approach and decisions) of the Functional Cluster Identity and Access Management for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations.
Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

This implementation provides a reference implementation that is meant to be used in prototype projects as well as a basis for production-grade implementations.
The main goal is to provide proof of concepts for identity and access management features specified in AUTOSAR Adaptive.
Optimizations for memory consumption and speed have been considered but they haven't played a major role in the overall software design and implementation.
Any series production project deriving from this implementation will have to further fulfill the safety constraints described in the industry standards.

# Purpose and functionality {#purpose_and_func}
The Identity and Access Management (IAM) offers grant query functionality for AUTOSAR Adaptive Platform.

A central instance, the [Access Manager](@ref class_overview_am), collects the grant information that is stored in a Manifest file on the system.

The [GrantQueryClient](@ref gqc_api_usage) provides methods to ease the implementation of Policy Enforcement Points (PEPs) in other functional clusters or services. It implements an IPC connection to the [Access Manager](@ref class_overview_am) to check if a specific grant has been allowed.

The implementation of ara:iam contains the access management aspects of the functional cluster. A demo functional cluster (fc) has been implementend as part of the sample-applications (subfolder sec_examples/demo_fc) to show a possible implementation of a PEP.

To identify the caller of a function from a functional cluster is the responsibility of the implementation of the PEP in the functional cluster itself. One possibility to identify a caller of a functional cluster could be the usage of unix domain sockets to communicate between the adaptive application (caller) and the functional cluster. This allows to obtain the process id (pid) of the caller. A possible implementation can found in the ipc library provided by iam. In combination with the process lookup API by the execution manager it is possible to map the pid to the calling application. It is up to the fc implementation to ensure that the (original) caller is still running and that the pid has not been reassigned to a different application during the duration of the lookup.

# Implementation status {#implementation_status}
An implementation of the [Access Manager](@ref class_overview_am) has been created.
The [Access Manager](@ref class_overview_am) can read simple a json file containing the grants and answer IPC queries for individual requests.
An [API](@ref gqc_api_usage) has been implemented to provide easy access to the grant information, hiding the technical details of the IPC communication from the clients.

# Known limitations {#known_limitations}
This is the list of limitations the reference implementation currently has:

* *Only demo grant available.* Currently one grant for demonstration and testing purposes is available.

# Deviations from specification {#spec_deviations}
No documented deviations.
