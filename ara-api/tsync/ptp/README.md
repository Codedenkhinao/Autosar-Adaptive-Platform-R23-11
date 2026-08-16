## TOC
1. Overview
2. Folder structure
3. Implemented features
4. Known limitations

## 1. Overview

This C++ code demonstrates the transport of Time information over Ethernet using gPTP (Precision Time Protocol)
according to AUTOSAR_PRS_TimeSyncProtocol and IEEE_802.1AS-2011_TSync_Protocol specifications.

The "ara_tsync_daemon" app (when acting as a PTP Master) sends the Master's Global Time value using PTP SYNC and FOLLOW_UP messages periodically, with a  
period = ptp_config.globalTimeTxPeriod (in seconds).

The "ara_tsync_daemon" app (when acting as a PTP Slave) reads the PTP SYNC/FOLLOW_UP messages, calculates the Slave's Local Time offset from the received   
precise origin timestamp (Master's Global Time) and provides the PTP offset that can be added to the Slave's clock timepoint to synchronize it with the  
Master's clock.

The "ara_tsync_daemon" app communicates with the Time Master (sample-applications/applications/TimeSyncProvider) and Time Slave   
(sample-applications/applications/TimeSyncConsumer) apps in the respective Adaptive machines via ARA::TSYNC shared memory. 

The sample-applications/applications/TimeSyncProvider/TimeSyncProviderInterface.json and sample-applications/applications/TimeSyncConsumer/TimeSyncConsumerInterface.json  
provide support for basic configuration of the "ara_tsync_daemon" application
  - SW or HW timestamping can be configured with ptpConfiguration.hardwareTimestamping parameter.
  - A basic measurement of the accuracy of synchronization can be enabled by setting ptpConfiguration.precisionMeasurement to true.
  - The LogSyncInterval can be specified in ptpConfiguration.globalTimeTxPeriod (in seconds).
  - Instance specifier of the Time Master and Time Slave clocks.

`NOTE:`
 - SW timestamping is enabled by default. Enable HW timestamps only if the underlying NIC supports. This can be checked
 with a tool like ethtool.
 - PTP PDELAY protocol (5.6.1 Pdelay Protocol for Latency Calculation) for calculating the propagation delay has  
not been implemented yet. So, to compensate for the propagation delay, set the PtpConfiguration.globalTimePropagationDelay
to an appropriate value.
- The "ara_tsync_daemon" app can be configured to as a PTP Master or a PTP Slave based on "timeSynchronizationInterface.interfaceType"  
value in sample-applications/applications/TimeSyncProvider/TimeSyncProviderInterface.json or sample-applications/applications/TimeSyncConsumer/TimeSyncConsumerInterface.json.

## 2. Folder structure
The folder structure is:

    ptp
    ├── include
    │   └──private
    |    └── ara
    │     └── tsync
    │       └── ptp
    ├── src
    └── test

*  Folder `include/` contains the headers.
*  Folder `src` contains source files of the PTP implementation.
*  Folder `test` contains unit tests.


## 3. Implemented features

The list of implemented features can be found in the document "Demonstrator Design of Functional Cluster Time Synchronization", especially in chapter "2 Overview on architecture".


## 4. Known limitations

The list of known limitations can be found in chapter "1.1 Known limitations" from the document "Demonstrator Design of Functional Cluster Time Synchronization".
