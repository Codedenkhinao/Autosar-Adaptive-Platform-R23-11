## TOC
1. [Folder structure](#folderstructure)
2. [Implemented features](#implfeatures)
3. [Known limitations](#limitations)

## <a name="folderstructure"></a>1. Folder structure

The folder structure is as follows:

```
phm
├── files
│   └── cmake
├── include
│   ├── private
│   |   └── ara
│   |       └── phm
|   └── public
│       └── ara
│           └── phm
└── src
    └── tests
```

*  Folder `include/public` contains the API definition for the *PHM* functional cluster
*  Folder `include/private` contains headers for *PHM* internal behavior
*  Folder `src` contains phm source files

## <a name="implfeatures"></a>2. Implemented features
### API definition
Reporting of checkpoints and health channel information (phm.h)

### Internal behavior
A supervised entity reports a *PHM* checkpoint to the *PHM* API.

*PHM* gets the related supervision checkpoint for the newly reported *PHM* checkpoint and passes the information to the Local Supervisions.

This process involves the following challenges:
1. How to get the supervision checkpoint from a PHM checkpoint?
2. How to trigger the appropriate supervision?
3. How to determine *LocalSupervisionStatus*

#### PHM checkpoint -> supervision checkpoint
The manifest provides the following configuration structure:
1. LocalSupervision contains all Alive, Deadline and Logical Supervisions


2. Alive Supervision references a single supervision checkpoint
3. Logical Supervision references initial checkpoints, final checkpoints, and allowed checkpoint transitions
4. Deadline Supervision references a checkpoint transition


5. A checkpoint transition references a source and a target supervision checkpoint
6. A supervision checkpoint references a *PHM* checkpoint within a supervised entity

The challenge during the implementation is how to walk through this structure in the opposite
direction since the start point from the code perspective is a newly reported PHM checkpoint.

#### Trigger a supervision
Any supervision inherits from the abstract class *LocalSupervision*. *PHM* has a member that holds references to all Local Supervisions.

```
PHM
└── LocalSupervision
    |
    ├── TemporalSupervision
    |   ├── AliveSupervision (1 checkpoint, count indications)
    |   └── DeadlineSupervision (2 checkpoints, deadline between source and target)
    |
    └── LogicalSupervision (multiple checkpoints, supervision graph defines allowed transitions)
```

It is possible to use a single supervision checkpoint for multiple Local Supervisions.

#### Determine *LocalSupervisionStatus*
The *LocalSupervisionStatus* describes the current health status of a supervised entity.
It is determined according to the specified state machine in AUTOSAR\_SWS\_HealthMonitoring (Foundation document).

## <a name="limitations"></a>2. Known limitations

The list of known limitations can be found in the document "Demonstrator Design of Functional Cluster Platform Health Management", section 1.1 "Known limitations".
