Introduction {#introduction}
============================

This document describes the design (approach and decisions) of the Functional Cluster Communication Management for AUTOSAR's Adaptive Platform Demonstrator.

The decisions taken for the AUTOSAR Adaptive Platform Demonstrator may not apply other implementations as the standard is defined by the specifications. Nevertheless, the Demonstrator may supplement and ease the understanding of the specifications.

# Known limitations {#known_limitations}

This is the list of limitations the reference implementation currently has:

- No common receive pool for events and fields. The middleware specification obviously expects a common pool of received data per event/field. All instantiated proxies then take shared ownership for all data that is valid for their specific caching strategy.

- The SOME/IP id value of 0xFFFE cannot be configured in the deployment of Events and Methods (implementation-reserved). The limitation comes from the current design of offering all possible Field combinations (getter, setter, notifier).

Additionally, the following features are part of the specification but are not implemented yet in the demonstrator:

- DDS Network Binding serialization/deserialization does not support data types ENUM_TYPE and ASSOCIATIVE_MAP

- E2E handling is supporting only a subset of all available E2E profiles, these are Profile 04, Profile 05, Profile 06, Profile 07, Profile 11 and Profile 22

- TLS handling is not implemented



# Deviations from specification for SOME/IP Network Binding {#spec_deviations}

The actual demonstrator implementation has the following deviations from the specification:

*Basic types*
- float32 and float64 are not serialised in IEEE754 format
- no byte order unification but pure dump into the serialisation stream

*Struct data types*
- attribute sizeOfStruct is not written into the output stream
- attribute sizeOfStructLengthFields is ignored

*Strings*
- unicode encoding not supported
- check on size of string depending on encoding (eg UTF-16LE and UTF-16BE strings shall have an even length) not supported
- no padding of unused memory in the serialiser with 0
- network byte order conversion between UTF-16LE and UTF16-BE not supported
- fixed length strings and dynamic strings are treated the same (ara::core::String)
- string size from the model is ignored

*Fixed-length strings*
- size of string is always written
- size of string is read as len when parsing, and then len chars are read
- no '\0'-terminator expected

*Dynamic-length strings*
- size of string assumes 1 byte per character

*Arrays*
- size is always written (no difference between fixed and dynamic length)
- size indicates number of elements, not size in bytes
- attribute sizeOfArrayLengthField is ignored (written size is always 32 bits)
- model is not queried for size of fixed-length arrays
- no support for optional elements/parameters

*Union*
- serialization of unions is not supported
- unions should be serialised with length (if sizeOfUnionLengthFields > 0), type and element field

*Maps, Unordered Maps, Sets, Unordered Sets*
- AUTOSAR_SWS_SOMEIPTransformer doesn't specify maps, set, unordered_map and unordered_set
- elements of type 'map' and 'unordered_map' are serialized like a vector of 2 values (vector of pair)
- elements of type 'set' and 'unordered_set' are serialized like a vector of a single value
- duplicated keys are read from the serialized stream and only the first value is taken, the next ones are ignored
