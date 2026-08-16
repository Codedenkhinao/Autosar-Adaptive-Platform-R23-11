Overview on architecture {#overview_on_architecture}
====================================================

The Platform Health Management (PHM) supervises the applications and could trigger a recovery action in case any supervised entity fails. The recovery actions are defined by the integrator based on the software architecture requirements for the Platform Health Management and configured in the manifests.

The Platform Health Management functional cluster provides following supervision to supervise the execution of software: 
1. Alive supervision
2. Deadline supervision
3. Logical supervision
4. Health channel supervision

# Design approach / Design principles {#design_approach}

The current implementation of supervision (alive, deadline and logical) is in form of PHM daemon. Multiple instances of same supervised entity is supported in the current implementation.

In order to implement PHM that can be used in prototype projects as well as a basis for production-grade implementations, ara::phm is provided in the demonstrator.
Current ara::phm implementaion provides following demonstrator artifacts:
1. PHM provides an interface to supervised entities about their supervision status and health status.
2. It provides an interface to report the currently reached checkpoint and reporting of health channel.
3. PHM configuration related to supervision modes is not supported.

The interfaces of Platform Health Management to other functional clusters are only informative and are not standardized.
