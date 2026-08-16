Introduction {#introduction}
============================

This document describes the implementation approach including design decisions of the Time Synchronization Functional Cluster (ara::tsync) and the Ethernet Time Synchronization Provider (ara_tsync_daemon) for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations as the standard is defined by the specifications. Nevertheless, the demonstrator may supplement and ease the understanding of the specifications.

The main goal for development of the Time Synchronization demonstrator code is to provide a proof of concept for time synchronization features specified in Adaptive AUTOSAR.

# Known limitations {#known_limitations}

The ara::tsync reference implementation does not yet include all the features mentioned in the current standard, or there are known issues that still need to be fixed in the standard but are already incorporated in the code:
- It is still to be discussed, if TBs shall be re-configurable. Demonstrator allows reconfiguration.
- OffsetTimeBaseProvider and OffsetTimeBaseConsumer implementation is missing.
- SetTime() implementation in SynchronizedTimeBaseProvider needs to be updated to trigger transmission on the bus via ara_tsync_daemon.
- Rate Correction measurement implementation for SynchronizedTimeBaseProvider and SynchronizedTimeBaseConsumer is missing.
- GetTimeLeap() implementation in SynchronizedTimeBaseStatus is missing and needs to be implemented.
- GetUserData() implementation in SynchronizedTimeBaseStatus is missing and needs to be implemented.

The Ethernet Time Synchronization Provider reference implementation (ara_tsync_daemon) has the following limitations:
- AUTOSAR Format messages are not implemented yet and hence, only one Time Base can be transported.
- Since propagation Delay measurement is not implemented, it is only possible to use a static propagation delay in the current implementation.
- Global Time Precision Measurement support is not implemented.
- Global Time Validation support is not implemented.

# Deviations from specification {#spec_deviations}

The current implementation of ara::tsync Functional Cluster in the AUTOSAR Adaptive Platform Demonstrator is mostly aligned with the SWS released in R22-11. However, there are still several gaps and missing spec items in the ara::tsync implementation..

The current implementation of Ethernet Time Synchronization Provider (TSP module) in the AUTOSAR Adaptive Platform Demonstrator is aligned with the PRS released in R22-11.

# Used OSS components {#used_oss_components}
This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS         | Version | Explanation  | Binding      | License      | License Version |
| :---------- | :------ | :----------- | :----------- | :----------- | :-------------- |
| Google Test | 1.8.0   | Unit testing | Not relevant | 3-Clause BSD | NA              |
