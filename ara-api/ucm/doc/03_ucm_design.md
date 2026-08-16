UCM design aspects
==================

This chapter details the design approach of the UCM implementation.

# Finite-state machine {#state_machine}

The state machine is implemented with specialized classes derived from generic
class PackageManagerState. The default implementations return error
codes. States which support the callable functions override these in their
internal implementation. The following figure shows which methods are
overridden.

\htmlonly
![State management classes](images/ucm_comp_state.svg)
\endhtmlonly
\image latex ucm_comp_state.pdf "State management classes" width=11cm

The following table describes the implemented state transitions. The event column lists
the possible external events *Activate*, *Cancel*, *Finish*, *ProcessSwPackage*,
*RevertProcessedSwPackages* and *Rollback* with a prefix '<' to indicate incoming direction.
Internal events are prefixed with '$' resp. '!' for error events.
The columns current state and next state list the state transition. The action column
shows which action is performed in the state. The prefix '>' shows outgoing messages
to the client.

Most client requests are answered after a state transition, e.g. the call to *Activate* is
received in state *Ready* but answered in *Activating*.

Other external events, e.g. *TransferStart* have no influence on the state changing
and are therefore not listed here to enhance clarity.

| Event                                                      | Current state | Next state   | Action                                                                 |
|------------------------------------------------------------|---------------|--------------|------------------------------------------------------------------------|
| `<Activate`                                                | Activated     | Activated    | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Activated     | Activated    | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Activated     | Cleaning-Up  | State change                                                           |
| `<ProcessSwPackage`                                        | Activated     | Activated    | `>ApErr: OperationNotPermitted`                                        |
| `<RevertProcessedSwPackages`                               | Activated     | Activated    | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Activated     | Rolling-back | State change                                                           |
| `$EnterState` from Ready                                   | Activating    | Activating   | Check dependencies                                                     |
| `$Success`                                                 | Activating    | Verifying    | `>Activate`                                                            |
| `!PrepareUpdateFailed`                                     | Activating    | Ready        | `>ApErr (Activate): PrepareUpdateFailed`                               |
| `!ErrorNoValidProcessing`                                  | Activating    | Ready        | `>ApErr (Activate): ErrorNoValidProcessing`                            |
| `!MissingDependencies`                                     | Activating    | Ready        | `>ApErr (Activate): MissingDependencies`                               |
| `<Activate`                                                | Activating    | Activating   | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Activating    | Activating   | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Activating    | Activating   | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Activating    | Activating   | `>ApErr: OperationNotPermitted`                                        |
| `<RevertProcessedSwPackages`                               | Activating    | Activating   | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Activating    | Activating   | `>ApErr: OperationNotPermitted`                                        |
| `$EnterState` from Activated (Finish)                      | Cleaning-Up   | Cleaning-Up  | Finalize the activation: (`CommitChanges()` for each processed Action) |
| `$EnterState` from Ready (RevertProcessedSwPackages)       | Cleaning-Up   | Cleaning-Up  | Finalize the revert: (`RevertChanges()` for each processed Action)     |
| `$EnterState` from Rolled-back (Finish)                    | Cleaning-Up   | Cleaning-Up  | Finalize the rollback: (`RevertChanges()` for each processed Action)   |
| `$Success` Finish                                          | Cleaning-Up   | Idle         | `>Finish`                                                              |
| `$Success` RevertProcessedSwPackages                       | Cleaning-Up   | Idle         | `>RevertProcessedSwPackages`                                           |
| `!NotAbleToRevertPackages` (for RevertProcessedSwPackages) | Cleaning-Up   | Ready        | `>ApErr (RevertProcessedSwPackages): NotAbleToRevertPackages`          |
| `!NothingToRevert` (for RevertProcessedSwPackages)         | Cleaning-Up   | Ready        | `>ApErr (RevertProcessedSwPackages): NothingToRevert`                  |
| `<Activate`                                                | Cleaning-Up   | Cleaning-Up  | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Cleaning-Up   | Cleaning-Up  | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Cleaning-Up   | Cleaning-Up  | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Cleaning-Up   | Cleaning-Up  | `>ApErr: OperationNotPermitted`                                        |
| `<RevertProcessedSwPackages`                               | Cleaning-Up   | Cleaning-Up  | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Cleaning-Up   | Cleaning-Up  | `>ApErr: OperationNotPermitted`                                        |
| `<Activate`                                                | Idle          | Idle         | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Idle          | Idle         | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Idle          | Idle         | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Idle          | Processing   | State change                                                           |
| `<RevertProcessedSwPackages`                               | Idle          | Idle         | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Idle          | Idle         | `>ApErr: OperationNotPermitted`                                        |
| `$EnterState` from Ready                                   | Processing    | Processing   | Create cancelable processing thread and start processing               |
| `$Success` Cancel                                          | Processing    | Processing   | `>Cancel`                                                              |
| `$Success` ProcessSwPackage                                | Processing    | Ready        | `>ProcessSwPackage`                                                    |
| `!InsufficientMemory`                                      | Processing    | Ready/Idle   | `>ApErr (ProcessSwPackage): InsufficientMemory`                        |
| `!InvalidManifest`                                         | Processing    | Ready/Idle   | `>ApErr (ProcessSwPackage): InvalidManifest`                           |
| `!InvalidTransferId` (for Cancel)                          | Processing    | Processing   | `>ApErr (Cancel): InvalidTransferId`                                   |
| `!InvalidTransferId` (for ProcessSwPackage)                | Processing    | Ready/Idle   | `>ApErr (ProcessSwPackage): InvalidTransferId`                         |
| `!ProcessedSwPackageInconsistent`                          | Processing    | Ready/Idle   | `>ApErr (ProcessSwPackage): ProcessedSwPackageInconsistent`            |
| `!ProcessSwPackageCancelled`                               | Processing    | Ready/Idle   | `>ApErr (ProcessSwPackage): ProcessSwPackageCancelled`                 |
| `<Activate`                                                | Processing    | Processing   | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Processing    | Processing   | Set cancel flag                                                        |
| `<Finish`                                                  | Processing    | Processing   | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Processing    | Processing   | `>ApErr (ProcessSwPackage): ServiceBusy`                               |
| `<RevertProcessedSwPackages`                               | Processing    | Processing   | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Processing    | Processing   | `>ApErr: OperationNotPermitted`                                        |
| `<Activate`                                                | Ready         | Activating   | State change                                                           |
| `<Finish`                                                  | Ready         | Ready        | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Ready         | Processing   | State change                                                           |
| `<RevertProcessedSwPackages`                               | Ready         | Cleaning-Up  | State change                                                           |
| `<Rollback`                                                | Ready         | Ready        | `>ApErr: OperationNotPermitted`                                        |
| `<Activate`                                                | Rolled-back   | Rolled-back  | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Rolled-back   | Rolled-back  | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Rolled-back   | Cleaning-Up  | State change                                                           |
| `<ProcessSwPackage`                                        | Rolled-back   | Rolled-back  | `>ApErr: OperationNotPermitted`                                        |
| `<RevertProcessedSwPackages`                               | Rolled-back   | Rolled-back  | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Rolled-back   | Rolled-back  | `>ApErr: OperationNotPermitted`                                        |
| `$EnterState` from Verifying or Activated                  | Rolling-back  | Rolling-back | Do the rollback (previous state of applications restored)              |
| `$Success`                                                 | Rolling-back  | Rolled-back  | `>Rollback`                                                            |
| `!NotAbleToRollback` from Activated                        | Rolling-back  | Activated    | `>ApErr (Rollback): NotAbleToRollback`                                 |
| `!NotAbleToRollback` from Verifying                        | Rolling-back  | Verifying    | `>ApErr (Rollback): NotAbleToRollback`                                 |
| `!NothingToRollback` from Activated                        | Rolling-back  | Activated    | `>ApErr (Rollback): NothingToRollback`                                 |
| `!NothingToRollback` from Verifying                        | Rolling-back  | Verifying    | `>ApErr (Rollback): NothingToRollback`                                 |
| `<Activate`                                                | Rolling-back  | Rolling-back | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Rolling-back  | Rolling-back | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Rolling-back  | Rolling-back | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Rolling-back  | Rolling-back | `>ApErr: OperationNotPermitted`                                        |
| `<RevertProcessedSwPackages`                               | Rolling-back  | Rolling-back | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Rolling-back  | Rolling-back | `>ApErr: OperationNotPermitted`                                        |
| `$EnterState` from Activating                              | Verifying     | Verifying    | Start thread to monitor application / platform restart                 |
| `$Success`                                                 | Verifying     | Activated    | State change                                                           |
| `!Fail`                                                    | Verifying     | Rolling-back | State change                                                           |
| `<Activate`                                                | Verifying     | Verifying    | `>ApErr: OperationNotPermitted`                                        |
| `<Cancel`                                                  | Verifying     | Verifying    | `>ApErr: OperationNotPermitted`                                        |
| `<Finish`                                                  | Verifying     | Verifying    | `>ApErr: OperationNotPermitted`                                        |
| `<ProcessSwPackage`                                        | Verifying     | Verifying    | `>ApErr: OperationNotPermitted`                                        |
| `<RevertProcessedSwPackages`                               | Verifying     | Verifying    | `>ApErr: OperationNotPermitted`                                        |
| `<Rollback`                                                | Verifying     | Rolling-back | Cancel monitor thread and do state change                              |

# Data flow

UCM basically has two data stores used for operation. First there is
a cache used to temporarily store transferred packages. The cache is used for
all clients, i.e. they can transfer packages in parallel as long as storage
and processing resources for the transfer are available.

This cache is then used for actual processing of the packages, i.e. making
modifications to the platform's NVM storage. The NVM storage is also used
to store package processing logs which enable investigation of error cases.
The report process reads from both NVM and also the cache to answer client
requests on available software. It also makes history data on package
processing available to the client.

UCM's API is intended to support an "A/B" NVM schema to update on inactive
storage and then switch that storage to become the active one. This could be
implemented e.g. using two partitions in a dual bank setup, a filesystem
supporting snapshots and subvolumes like btrfs, a versioning system like
OSTree or a directory hierarchy.

A concrete implementation is to a certain degree hardware dependent as it
has to interact with the bootloader, i.e. to choose active partitions and
configure watchdogs.

The demonstrator uses a custom transaction system based on versioned
directories with an atomically switched index file. It is described in
\ref nvm.

The following figure shows the data flow for UCM.

\image latex ucm_pkgmgr_data_flow.pdf "Data flow of Package Manager" width=14cm

# Control flow

Due to safety requirements in case of interrupted updates UCM package
manager's interface towards Diagnostic Service Applications (DSA)
is very state dependent.

Currently only version requests and logging can be called independent of
the state. Therefore the internal implemenation also follows a specific path.
The following picture shows a control flow diagram of the Package Manager.

\htmlonly
![Control flow of Package Manager](images/ucm_pkgmgr_ctrl_flow.svg)
\endhtmlonly
\image latex ucm_pkgmgr_ctrl_flow.pdf "Control flow of Package Manager" width=14cm

# Class Overview {#class_overview}

## Package Manager {#package_manager}

Package Manager is the main deliverable provided by Update And Configuration
 Management functional cluster. It implements most of the features described
  in the Update And Configuration Management specification 7.1 UCM.

\htmlonly
![Package Manager - class diagram](images/ucm_class_diagram.svg)
\endhtmlonly
\image latex ucm_class_diagram.pdf "Package Manager - class diagram" width=16cm

The Package Manager instantiates a PackageManagementApplication object that handles
the operation of the service interface and signals (e.g. SIGTERM).

The main service provided by UCM's Package Manager is ProcessSwPackage.

The function extracts a software package to a temporary location. It then
parses the software package manifest to check the operation type requested.

## Parsing component {#parsing}

The parsing component has interfaces to the Package Manager which
enable the latter one to get information on the installed components.

The following figure shows the component overview.

\htmlonly
![Parsing component](images/ucm_comp_parsing.svg)
\endhtmlonly
\image latex ucm_comp_parsing.pdf "Parsing component" width=14cm

## Storage components {#storage}

As a software package can contain an \ref install_action, a \ref remove_action,
or an \ref update_action request,
different actions are created by the action generator
depending on the input SoftwarePackage passed to the PackageManager's
ProcessSwPackage() method.

The ReversibleAction class defines three virtual methods to be implemented by subclasses:

- An Execute() method which is called when the ProcessSwPackage() is called on that package.
- A RevertChanges() method which reverts all changes done in the Execute method.
- A CommitChanges() method which finalizes the changes done in the Execute method.

The methods RevertChanges() and CommitChanges() are called when entering
the CleaningUp state. If entering the state via a RevertProcessedSwPackages()
call from the client RevertChanges() is called. If entering the state due
to a Finish() call the executed method depends on whether a rollback was
done.

|                             | RevertChanges() | CommitChanges() |
|-----------------------------|-----------------|-----------------|
| Finish()                    |                 |        X        |
| Finish() after Rollback()   |        X        |                 |
| RevertProcessedSwPackages() |        X        |                 |

The storage component implements the class SWCLManager which indexes the
platforms NVM for software clusters directories and parses their manifest
files. It provides
function AddSWCLChangeInfo() which adds the changes done by a specific software
package. This information is accessed by GetSwClusterChangeInfo(). After
Finish() the change information is reset by calling ResetSWCLChangeInfo() and
the SWCLManager reindexes the present SWCLs to answer client requests
to GetSwClusterInfo().

The following figure shows the component overview.

\htmlonly
![Storage component](images/ucm_comp_storage.svg)
\endhtmlonly
\image latex ucm_comp_storage.pdf "Storage component" width=14cm

### InstallAction {#install_action}

In case of an InstallAction, the SoftwarePackage object
created by the parsing component is
processed by the action. It contains references to the
SoftwareCluster's artifacts that will be written to the filesystem.
For the Execute method it moves the extracted software cluster
directory to the final location into a subdirectory named by
its version number, see \ref filesystem_layout for details.
A reference is added in the SWCLManager by calling AddSWCL with
the state set to kAdded.
For the RevertChanges method it removes the
newly created directory and the reference in the SWCLManager.
On CommitChanges no action
is taken as the software cluster is kept and its state changes
to kPresent in the SWCLManager.

### RemoveAction {#remove_action}

In case of a RemoveAction, the Execute method sets the software cluster
as kRemoved in the SWCLManager.
The RevertChanges sets its state back to kPresent.
On CommitChanges the software cluster
directory is removed. The software cluster is removed from the
SWCLManager.

### UpdateAction {#update_action}

An update extracts the software clusters new version to the file
system and sets the associated Software Cluster object in the
SWCLManager to state kUpdated on Execute call.
On RevertChanges the new version is removed again
from the filesystem.
On CommitChanges the old version is removed from
the filesystem.

The following table lists the filesystem actions and the state to set
the software cluster to for each method.

|                       | InstallAction | RemoveAction | UpdateAction            |
|-----------------------|---------------|--------------|-------------------------|
| Execute               | move / kAdded | - / kRemoved | move (new) / kUpdated   |
| RevertChanges         | delete / -    | - / kPresent | delete (new) / kPresent |
| CommitChanges         |  - / kPresent | delete / -   | delete (old) / kPresent |

Actions are owned by the FilesystemSWCLManager and implicitly form a transaction
supported by the state machine flow.

### Activate and Rollback {#activation_rollback}

After processing is finished activation can be performed. In this step
the package manager performs dependency checks of the
installed software for all software clusters with state kAdded, kUpdated or kPresent.
If the check is successful it creates a new processes list including the
installed and updated processes whose software cluster are not in state kRemoved
as well as the platform-level applications. After the file is generated it is
switched with the current processes list which is still kept for a
possible rollback.

In case of rollback the backup process list becomes active again
and is send to EM.

### Finish {#finish}

If Finish() has been called after Rollback() it removes everything that
was added during the prior processing, i.e. updated and newly installed
software clusters by calling the RevertChanges function for each ReversibleAction
and deletes the newly created processes list.

If Finish() has been called after Activate() without a rollback it
removes uninstalled software clusters and old versions of updated
software clusters by calling CommitChanges for each ReversibleAction.
The old version of the processes list is also deleted.

# Usage of the service interface {#service_interface}

UCM's Package Manager offers a service interface via ara::com. The sample
application is implemented against this interface and executes a basic
update sequence. The sequence is documented in
AUTOSAR_SWS_UpdateAndConfigManagement, in particular refer to chapter 10
"Sequence diagrams".

# Interfaces to the packaged application {#interfaces_to_apps}

UCM specification for this release does not contain interfaces towards a
packaged application which the latter could use for example to execute
OnUpdate calls, e.g. to migrate its own persistency data to a new structure.
Therefore also the demonstrator implementation does not contain interfaces
towards packaged applications at this point.
