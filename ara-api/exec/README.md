## TOC
1. Directory structure
2. Implemented features
3. Known limitations


## 1. Directory structure

The Execution Management FC directory structure is designed as a Multipart FC and contains the Execution Management sub-project of AUTOSAR APD.

The directory structure is:

    exec
    ├── doc
    ├── files
    │   ├── cmake
    │   └── pkgconfig
    ├── include
    │    private
    │   │   └── ara
    │   │       └── exec
    │               └── internal
    |   ├── protected
    |   |   └── ara
    |   |       └── exec
    |   |           └── internal   
    │   └── public
    │       └── ara
    │           └── exec
    ├── src
    │   ├── execution-manager
    │   │   ├── include
    │   │   │   └── ara
    │   │   │        └── exec
    │   │   ├── src
    │   │   └── test
    │   ├── libcommon
    │   │   ├── src
    │   ├── libexecution-client
    │   │   └── src
    │   ├── libfindprocess-client
    │   │   ├── src
    │   │   └── test
    │   ├── libfindprocess-common
    │   │   ├── src
    │   │   └── test
    │   ├── libstate-client
    │   │   └── src
    |   |   └── test
    │   └── test
    │       ├── demo-process
    │       ├── demo-state-player
    |       ├── execution-client-test
    │       ├── execution-dependency
    │       ├── process-timeout
    │       ├── state-client
    │       └── update-reparsing-test
    ├── CMakeLists.txt
    ├── INSTALL.md
    ├── LICENSE
    └── README.md

*  Directory `doc` contains documentation fragments that are parts of the generated FCDesign document.
*  Directory `files` contains auxiliary files for sharing the CMake project between other APD sub-projects.
*  Directory `include` contains public, protected and private internal header files.
*  Directory `src/execution-manager` contains the targets to build the Execution Manager executable.
*  Directory `src/execution-manager/include` contains the header files of the Execution Manager; these header files are used only the Execution Manager target. 
*  Directory `src/libcommon` contains the targets to build object files which are internally used by all the other targets of Execution Management FC.
*  Directory `src/libfindprocess-client` contains the targets to build the FindProcess Client library.
*  Directory `src/libfindprocess-common` contains the targets to build the object files needed by libfindprocess-client as well as the execution-manager application
*  Directory `src/libexecution-client` contains the targets to build the Execution Client library.
*  Directory `src/libstate-client` contains the targets to build the State Client library.

## 2. Implemented features

The list of implemented features can be found in "Demonstrator Design of Functional Cluster Execution Management", especially in chapter "1.3 - Introduction/Implemented spec items".


## 3. Known limitations

The list of known limitations can be found in "Demonstrator Design of Functional Cluster Execution Management", especially in chapter "1.1 - Introduction/Known limitations".
