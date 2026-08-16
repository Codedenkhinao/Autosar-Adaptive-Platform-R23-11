## Components
The Execution Management includes a few components:
* Executable for Execution Manager
    * The binary is installed to '/usr/sbin/execution-manager'.
    * A symbol link is created for the binary to '/sbin/init'.
* Static library for Execution Client API
    * The library is installed to '/usr/lib/libara_exec-execution-client.a'.
    * The library headers are installed to '/usr/include/ara/exec/'.
* Static library for Find Process Client API
    * The library is installed to 'usr/lib/libara_exec_find_process_client.a
    * The library headers are installed to '/usr/include/ara/exec/internal'.
* Static library for State Client API
    * The library is installed to '/usr/lib/libaraexec_state_client.a'.
    * The library headers are installed to '/usr/include/ara/exec/'.

## Building using Yocto
The components are included into image `core-image-apd-minimal` and all other available images. To build it, follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]).

    $ source yocto-layers/ara-init-build-env
    build$ MACHINE=qemux86-64 bitbake core-image-apd-minimal

After the bitbake build has been successfully completed, you can check for the results in yocto build folder. For `MACHINE=qemux86-64` it is `poky/qemux86-64/work/core2-64-poky-linux/`.

It is also possible to build a specific component, for example:

    $ source yocto-layers/ara-init-build-env
    build$ MACHINE=qemux86-64 bitbake ara-exec

## Building using *AUTOSAR SDK*

As an alternative you can use the *AUTOSAR SDK* for building the Execution Management components.
Please see the [Yocto SDK guide][build-sdk] in the Autosar wiki for more information.

The Execution Management is built by CMake thereby the build results are located in the used build directory and follow the cmake conventions.

[build]: https://wiki.autosar.org/doku.php?id=apd_user_guide:build:start
[build-qemu]: https://wiki.autosar.org/doku.php?id=apd_user_guide:build:general
[build-sdk]: https://wiki.autosar.org/doku.php?id=apd_user_guide:sdk:start

## Testing
The Execution Management FC has a set of tests which can be divided into integration tests and unit tests.

The integration tests are next:

* ExecutionClient Test
    This is a functional test. It contains a full test configuration for an ECU with 2 dummy applications and one auxiliary State Manager application.
    Execution Manager is started by the test application and uses this configuration. The auxiliary State Manager takes care of switching the MachineFG states from Startup to Driving and then to Parking and last, to Shutdown. Each state switch is a separate test case. When activating the Driving state, EM starts a process that tries to report its ExecutionState although it is marked as non-reporting. If the report were successful, the application would abort and the test would fail as MachineFG would be in Undefined Function Group State. When switching to Parking state, EM starts a process that tries to report its ExecutionState twice. While the first report shall be successful, the second one shall be rejected. If either report is mishandled, the application aborts and the test case fails. Thus, only if all state switches are successful and no application abort occurs, the test can pass.
* Execution Dependency Test
    This is a complex functional test. It contains a full test configuration for an ECU with 6 dummy applications and an auxiliary State Manager application. Execution Manager is started by the test application and uses that configuration. The configuration simulates various execution dependency cases. Instead of executing the dummy applications, their execution is mocked by mocked system calls of `execv()` and `kill()` that emit specific log messages. The test application expects these specific log messages in the correct order as expected by the configured execution dependencies.
* Process Timeout Test
    This is a complex functional test. It contains a full test configuration for an ECU with one dummy application and an auxiliary State Manager application. Execution  is run using that configuration. When starting the dummy application during switch to MachineFG state Driving, the start will result in an enter timeout which lets the state transition fail. The test application expects the switch to Driving MachineFG state to fail, but all other state transitions to succeed.
* State Client Test
    This is a complex functional test. It contains a full test configuration for the ECU. The configuration includes the test application and five auxiliary applications. Execution Manager uses that configuration. The test application uses StateClient API and verifies return codes and output parameters.    
* Update & Reparsing Test
    This is a functional test. It contains a full test configuration for the ECU. The configuration contains a test application acting as an auxiliary State Manager and several auxiliary applications that are subject to an update. Execution Manager is started by a bash script with the dedicated test config acting as the root path. The ECU is brought to Driving state and the other test applications that are part of a non-MachineFG FunctionGroup are started as well. Then, this FunctionGroup is switched off and an update is simulated by executing a bash script that first installs a new application by copying it from a dedicated directory, then removes an existing application and lastly provides updates to the remaining applications. When bringing the updated FunctionGroup to Verify state, EM reparses the Execution Manifests and detects the changes. If this step is successful, the custom FunctionGroup is brought to Running state again before the entire ECU is shut down to exit the test case.

The unit tests of Execution Manager executable target are next:

* Execution Manager Machine Manifest Test
    This is a regular gtest. It checks loading of a processed Machine Manifest. We need to update it when add/remove/change structure and serialization rules of the processed Machine Manifest.
* Execution Manager Execution Manifest Test
    This is a regular gtest. It checks loading of a processed Execution Manifest. We need to update it when add/remove/change structure and serialization rules of the processed Execution Manifests.
* Execution Manager OS Filesystem Test
    This is a regular gtest. It checks the helper functions for work with filesystem.
* Execution Manager ModelledProcess Test
    This is a regular gtest. It checks that class ModelledProcess initializes its attributes correctly from the strings and the Execution Manifest passed to the constructor. Additionally, public functions of class ModelledProcess are tested.
* Execution Manager Executables Parser Test
    This is a regular gtest. It checks that class ExecutablesParser is correctly parsing the directories containing Executables.
* Execution Manager Executables Handler Test
    This is a regular gtest. It checks that the ExecutablesHandler class correctly handles Executables specified in a dedicated test configuration. To also test correct behavior at reparsing after an Update, a bash script is executed during the test to simulate an update. This script installs, removes and updates applications contained in the test configuration.
* Execution Manager StateChangeHandler Test
    This is a regular gtest. It checks various FunctionGroupState changes including changes with complex execution dependencies, along with errors that can happen during the execution.
* Execution Manager ExecManifestParsingErrorDomain Test
    This is a regular gtest. It checks that the ExecManifestParsingErrorDomain works correctly, that is, it emits the correct error messages for the user and can throw exceptions from error codes.
* Execution Manager Dependency Calculator Test
    This is a regular gtest. It checks that the dependency calculation of Execution Manager works correctly on a test configuration of test applications.
* Execution Manager FunctionGroup Test
    This is a regular gtest. It checks that the EM-internal FunctionGroup class handling works properly.


The unit tests of State Client library target is next:

* State Client Serialization Test
    This is a unit test for pack/unpack functions which are used for StateClient API.

The unit tests for FindProcess Client & Common API
* Find Process Test
    These tests are for the process lookup used for the Identity and Access Management API.


All tests are defined as CMake tests and can be executed on a Linux development system under the conditions described on the [corresponding AUTOSAR wiki page][wikiunittest].

All tests are deployed to target image "core-image-apd-devel" and can be run on the target using the following steps:
* Run the qemu target with changed link to init program: 'runqemu qemux86-64 core-image-apd-devel nographic'
* In the target console execute the following
```sh
    # cd /usr/bintest/
    /usr/bintest # ls -l apd-exec-test*
    -rwxr-xr-x    1 root     root          apd-exec-testexec-manifest-parsing-error-domain
    -rwxr-xr-x    1 root     root          apd-exec-testexecutables-handler
    -rwxr-xr-x    1 root     root          apd-exec-testexecutables-parser
    -rwxr-xr-x    1 root     root          apd-exec-testexecution-dependency
    -rwxr-xr-x    1 root     root          apd-exec-testexecution-manager-filesystem
    -rwxr-xr-x    1 root     root          apd-exec-testexecution-manager-manifest-execution
    -rwxr-xr-x    1 root     root          apd-exec-testexecution-manager-manifest-machine
    -rwxr-xr-x    1 root     root          apd-exec-testexecution-manager-modelled-process
    -rwxr-xr-x    1 root     root          apd-exec-testexecution-manager-state-change-handler
    -rwxr-xr-x    1 root     root          apd-exec-testfind-process-client
    -rwxr-xr-x    1 root     root          apd-exec-testfind-process-common
    -rwxr-xr-x    1 root     root          apd-exec-testfunction-group
    -rwxr-xr-x    1 root     root          apd-exec-testprocess-timeout
    -rwxr-xr-x    1 root     root          apd-exec-teststate-client
    -rwxr-xr-x    1 root     root          apd-exec-teststate-client-serialization
    -rwxr-xr-x    1 root     root          apd-exec-testupdate-reparsing
    /usr/bintest # ./apd-exec-testexecution-manager-filesystem
    Running main() from gtest_main.cc
    [==========] Running 1 test from 1 test case.
    [----------] Global test environment set-up.
    [----------] 1 test from ExecOsFilesystem
    [ RUN      ] ExecOsFilesystem.BuildPath
    [       OK ] ExecOsFilesystem.BuildPath (1 ms)
    [----------] 1 test from ExecOsFilesystem (1 ms total)
    [----------] Global test environment tear-down
    [==========] 1 test from 1 test case ran. (5 ms total)
    [  PASSED  ] 1 test.
    /usr/bintest #
```

Note: all our tests have prefix "apd-exec-test"

All tests are run on our CI server.

[wikiunittest]: https://wiki.autosar.org/doku.php?id=ap_dev_guide:guidelines:unit_testing
