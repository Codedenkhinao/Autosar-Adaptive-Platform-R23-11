Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Functional Cluster REST for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply to other implementations as the standard is defined by the specifications. Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

This implementation of Functional Cluster REST software provides a reference implementation that is meant to be used in prototype projects. The main goal here was to provide proofs of concept for apd::rest features specified in the REST specification of AUTOSAR Adaptive Platform. No static or dynamic code analysis has been performed, therefore any series production project deriving form this implementation, will have to further fulfill the safety constraints described in the industry standards.

# Used OSS components {#used_oss_components}
This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS | Version | Explanation | Binding | License | License Version |
| :----------------------------- | :--------------- | :------------------------------------------ | :----------------------------------------------------- | :--------------------------- | :------------------- |
| RapidJSON | 1.1.0 | Used for JSON de-/serialization of payload | header only, static linked | MIT | -NA- |
| Poco | 1.7.1 | HTTP implementation | dynamic linked | Boost Software License | 1.0 |

# Known limitations {#known_limitations}

- apd::rest::Events not implemented.

# Deviations from specification {#spec_deviations}
