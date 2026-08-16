Overview on architecture {#overview_on_architecture}
====================================================

# Design approach / Design principles {#design_approach}

The high-level logging API for AUTOSAR Adaptive Applications provides simple to use log methods and additional formatting utilities. It abstracts housekeeping work of used back-ends as much as possible in order to offer a convenient way of doing actual logging for developers. In addition to that, the API is designed to be easy extendable to enable developers to log own custom data types.


# Overview on architecture {#arch_overview}

The public API consists of the following modules:
- Common Types (Definitions of data types used within the API namespace)
- Logger class (Represents a log context as defined in DLT protocol)
- LogStream class (Represents a log message that is associated with a log context)
- Main logging interface (Accumulation of various functions for the API usage)

The internal business logic of the Log and Trace Functional Cluster is designed to manage all necessary resources life time as well as the correct de-/registrations phases of the underlying back-end.

# Class Overview {#class_overview}

## Logger

Class representing a DLT logger context. DLT protocol defines so called "contexts" which can be seen as logger instances within one application or process scope.

Refer to the Logger class API chapter, for further detailed description.

## LogStream

Class representing a log message. A log message is always associated to a certain log context. To append data (log arguments) to the message, insert stream operators are to be used.

All of the plain old data types are supported out of the box, but it can be extended to understand new/custom data types, simply by providing own operator<< implementations.

Refer to the LogStream class API chapter, for further detailed description.
