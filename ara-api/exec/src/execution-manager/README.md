TOC
===================
1. Folder structure
2. Build instructions
3. Implemented features


1. Folder structure
===================

This C++ code intends to show the *Execution Management* demonstrator.

* Folder `include` and `src` contain source files for the Execution Manager application.
* Folder `addon` contains the source code, manifest files and `CMakeLists.txt` for four Test Application and an MachineManifest configuration. Those applications will be built and installed together with the *Execution Manager* binary.
* Folder `test` contains unit tests for all implemented classes. To build those unit tests together with the Execution Manager, flag `BUILD_ADAPTIVEAUTOSAREXECUTIONMANAGER_TESTS` shall be set to `ON` in the main `CMakeLists.txt`.
* Folder `doc` contains the documentation of all implemented classes.


2. Build instructions
===================

Prerequisites:
* *CMake* installed on the system
* *gcc*/*g++* installed on the system
* *GTest* and *GMock* libraries installed
* *libplatform* library installed
* *ara_exec* (*EM* API) library installed

To build and install the *Execution Manager* application and the additional content execute the following commands:

    $ mkdir <build-folder>
    $ cd <build-folder>
    $ cmake <source-folder>
    $ make
    $ make install

The following executables will be built and installed during this process:
- Executable *adaptiveAutosarExecutionManager* will be installed under `/usr/sbin`.
- The four test applications will be installed under `/opt/TestAppl<1..4>`.


3. Implemented features
===================

- *EM* scanes `/opt` to identify the installed applications. Each subfolder of `/opt` shall contain a valid folder structure as following:

        /opt
        ├── App1
        │   ├── bin
        │   └── etc
        │
        └── App2
            ├── bin
            └── etc

- The application binary will be available in `bin` and the Application Manifest will be installed under `etc`.
- *EM* executes sets of applications as defined by *Machine State*.
- Within one *Machine State* the applications are executed in order, based on the dependency information extracted from Manifest.
- For each valid application *EM* forks into a new process, the application binary is bounded to the new child process.
- *EM* forwards the application arguments specified in Manifest during application execution.
- Multiple instantiated application are allowed. For each deplayed Manifest a new instance of application will be created.
- *EM* monitors executed application, in case of unexpected termination it takes one of the following action as specified in Manifest:
    - `NoAction`
    - `ApplicationRestart`
    - `SystemRestart`
    - `SystemShutdown`
- *EM* offers application internal state report interface to all *AA*. This internal state is considered when confirming the *Machine State* change.
- *EM* offers Machine State request interface in order to support *Machine State Management*.
