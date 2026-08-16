Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Functional Cluster Log and Trace for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply other implementations as the standard is defined by the specifications. Nevertheless, the demonstrator may supplement and ease the understanding of the specifications.

The main goal for development of the Log and Trace demonstrator code was to provide a proof of concept for the Functional Cluster features specified in AUTOSAR Adaptive.

This reference implementation does not realize the whole logging framework but utilizes the open source Genivi DLT-daemon and its API library as the logging communication protocol. That means, this demonstrator realizes a high-level abstraction API towards underlying back-end implementations, whereas further updates or even exchanging the whole back-end, won't influence the standardized public interfaces.

# Used OSS components {#used_oss_components}
This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS                            | Version                         | Explanation                                 | Binding                                                | License                      | License Version      |
| :----------------------------- | :------------------------------ | :------------------------------------------ | :----------------------------------------------------- | :--------------------------- | :------------------- |
| COVESA DLT daemon              | master (commit hash 6a3bd901d8) | DLT protocol implementation                 | Headers and API lib, dynamic linked                    | MPL                          | 2.0                  |
| Google Test                    | master (commit hash 9e71237221) | Unit testing                                | statically linked                                      | 3-Clause BSD                 | NA                   |
