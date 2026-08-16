Overview on architecture {#overview_on_architecture}
====================================================

This chapter gives an overview on the UCM architecture. It covers \ref interfaces_to_fcs, information on the \ref design_approach, \ref used_oss_components and a \ref class_overview.

# Interfaces to other functional clusters {#interfaces_to_fcs}

UCM has multiple interfaces to other functional clusters on the Adaptive
Platform as depicted in the figure below. The following subsections
describe the implemented as well as the planned interfaces.

\htmlonly
![Interfaces to other functional clusters](images/ucm_interfaces_fcs.svg)
\endhtmlonly
\image latex ucm_interfaces_fcs.pdf "Interfaces to other functional clusters" width=15.5cm

## UCM Master {#if_ucm_master}

UCM service interface can be used by UCM Master to implement vehicle-level
update functions. UCM Master is further referred to as as Vehicle Package
Manager (VPM) in this document.

## State Management {#if_state_management}

For full operation, UCM has to be able to set machine modes, start,
stop or restart Adaptive Applications or Functional Clusters. This is
done using interfaces towards State Management. For this relaease 
State Management offers partial implmentation of the UpdateRequest 
service interface.

## Persistency {#if_persistency}

UCM uses persistency to store state information to resume after an
intended or unintended reboot.

## Diagnostics {#if_diag}

In order to support Software Clusters having an own diagnostics target
address UCM needs to have interfaces to functional cluster Diagnostics.
These interfaces shall be used to inform Diagnostics about newly
installed or removed Software Clusters so that Diagnostics can properly
handle requests targeted to them.

As UCM currently only implements Software Clusters without a dedicated
diagnostics target address these interfaces are neither
defined nor implemented.

## Identity and Access Management {#if_identity_and_access_management}

UCM currently has no implemented interface towards Identity and Access
Management. An implementation of a Policy Enforcement Point (PEP) is planned
for later releases.

## Crypto library {#if_crypto}

UCM needs to verify authentication of received packages using the
`ara::crypto` library.

As the crypto library is not yet available, UCM currently uses the botan
library directly for verifying authentication of software packages.

# Design approach {#design_approach}

## Components {#design_components}

\htmlonly
![Update And Configuration Management software - high level component diagram](images/ucm_component_model.svg)
\endhtmlonly
\image latex ucm_component_model.pdf "Update And Configuration Management software - high level component diagram" width=10cm

- **Package Manager** software component is the central component of UCM
implementation. It has the following components.
  - **Parsing** handles the packages and UCM's platform metadata
  - **Storage** is responsible for writing packages to the Non-Volatile Memory (NVM)
  - **Fsm** handles internal state dependent behaviour
- **Vehicle Package Manager** software component is the central component of UCM
master implementation. It has the following components.
  - **Parsing** handles the vehicle package metadata
  - **CampaignSteps** handles the campaign steps created from the vehicle package input
  - **FSM** implements the state machine of VPM
  - **Subordinates** provides an access to all the UCM subordinates of the campaign
  - **VehicleDriverApplication** allows to fetch the approval from the Driver in order to proceed with the campaign
- **UCM Lib** contains shared functionality used by both UCM and VPM
  - **Transfer** implements different means to receive an update
  - **Extraction** implements different extraction methods
  - **Crypto** wraps the botan library

The Update And Configuration Management cluster processes software clusters
containing a set of applications. It offers services for installing,
 uninstalling and updating software clusters and their content.

# Used OSS components {#used_oss_components}

This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS           | Version   | Explanation           | Binding                      | License                      | License Version      |
| :------------ | :-------- | :-------------------- | :--------------------------- | :--------------------------- | :------------------- |
| -Boost-       | -1.72.00- | -Filesystem access-   | -header only, static linked- | -Boost Software License-     | -1.0-                |
| -Boost-       | -1.72.00- | -Statechart-          | -header only, static linked- | -Boost Software License-     | -1.0-                |
| -Google Test- | -1.10.0-  | -Unit testing-        | -Not relevant-               | -3-Clause BSD-               | -NA-                 |
| -POCO-        | -1.9.4-   | -Archive extraction-  | -Dynamic linking-            | -Boost Software License-     | -1.0-                |
| -botan-       | -2.14-    | -Crypto operations-   | -Dynamic linking-            | -2-Clause-BSD-               | -NA-                 |

# Safety and security aspects of the implementation {#safety_and_security}

This section covers security and safety issues of the current
implementation.

## Security {#security}

UCM uses public key cryptography to verify vendor and packager signature
in a Software Package.

There is currently no enforced authorization check of requests to UCM's
service interface. In particular, the transfer id assigned to the client
on TransferStart and used in subsequent calls to other methods of the
service interface shall not be regarded as a security feature.
For future releases, an implementation of a PEP shall adress these
authorization issues.

## Safety {#safety}

The implementation is currently not safe against interruption of package
processing and may not be able to recover from power loss or similar in
all operation states.
In particular, if power loss occurs during processing, activation or
rollback phase, UCM will be in an inconsistent state as no recovery
mechanisms are implemented.
