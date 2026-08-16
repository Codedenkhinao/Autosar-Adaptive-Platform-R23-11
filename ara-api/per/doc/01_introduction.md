Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Persistency Functional Cluster for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations as the standard is defined by the specifications. Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

The main goal for development of the Persistency Functional Cluster demonstrator code is to provide a proof of concept for Persistency Functional Cluster features specified in AUTOSAR Adaptive.


# Known limitations {#known_limitations}

This chapter lists all known limitations, not yet implemented features and missing SWS items for the Persistency Functional Cluster.

- Encryption/decryption does not yet use the ara::crypto API.
- The classes KeyValueStorage and FileStorage are currently implemented as abstract classes.
- Some of the latest changes in the SWS (e.g. the deletion of move constructors/operators) have not yet been incorporated in the implementation.


