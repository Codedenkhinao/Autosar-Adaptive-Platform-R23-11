# Title

One-paragraph description of this software component.


## Getting started

A short text about how to use this software component in your own project.
A very short, very simple code example showing a few functions of the most important classes. Namespaces can be stripped, as can error handling.

    char buf[1024];
    BufferView buffer(buf);
    uint32_t crc = CRC::CalculateCRC32(buffer, true);
    crc = CRC::CalculateCRC32(buffer, false, crc);
    crc = CRC::CalculateCRC32(buffer, false, crc);
    // etc.

### Prerequisites

List packages that need to be installed before this software can be used "in production":
* *CMake*
* A supported C++ compiler
* *\<other FCs\>*
* *\<shared code from the APD\>*

### Installing

This software component can be built within the AUTOSAR SDK, or directly on the host (for supported host systems).
When using the SDK, you need to prepare your environment first; see the SDK documentation for details on this.

Building and installing the software is then done with CMake in regular way:

    $ cmake .../path/to/source/dir
    $ make
    $ make install

When building on the host, you may control the installation target directory by setting `CMAKE_INSTALL_PREFIX` to an appropriate path.


## Running the tests

### On the target environment

For running the tests in a target environment, change into the build folder, build the software (see above), and then run:

    $ tools/bin/run-unit-tests.sh

### On the host

These tests can also be run on your host. In order to do this, change into the build folder, build the software (see above), and then run:

    $ make test

### Testing prerequisites

In order to run the tests, these additional packages are needed on your system:
* *gtest* (tested with v1.8.0)
* *gmock* (tested with v1.8.0)
* *Docker CE* (tested with vA.BC)
