# Build instruction:
## Prerequisites:
* wrsomeip library installed in /tmp/wrsomeip directory, refer to:<br>https://wiki.autosar.org/doku.php?id=ap_dev_guide:infra:wrsomeip#building
* LD_LIBRARY_PATH contains wrsomeip installation folder:<br>
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/tmp/wrsomeip/lib

## Building:
1. cd .../path/to/PerformanceTest
2. mkdir build && cd build
3. cmake .. -DCMAKE_INSTALL_PREFIX=/tmp/wrsomeip
4. make
5. make install

As a result test applications will be installed in /tmp/wrsomeip directory


# Running someipDaemon

Can be done from any working directory

## Prerequisites:
* wrsomeip library installed in /tmp/wrsomeip directory

## Steps:
1. set someip env variable:<br>
export WRSOMEIP_CONFIG_PATH=/tmp/wrsomeip/etc/wrsomeip/wrsomeip.json

2. run daemon:<br>
/tmp/wrsomeip/bin/someipDaemon


# Running manually test applications with method-based communication:

Can be done from any working directory

Test case consists of one client and one server application offering a single service.<br>
Test scenario uses remote method call for communication between test applications.<br>
After the client detects that the service is available, it sends a request to the server with a byte array.<br>
Server sorts received bytes and sends them back in the response message.<br>
The response payload is verified on the client side.<br>
There are dedicated time limits for both service availability notification and the message exchange
which abort the client application when exceeded.<br>
Service availability timeout will terminate the client when the server is started much too late (around one minute after the client).<br>
Message exchange timeout will terminate the client a few seconds after successful service availability notification
when no response from the server is received (which indicates communication problem).<br>
Client and server applications can be started in any order, as synchronization mechanism for service usage is used on both sides.

## Prerequisites:
* test applications are compiled and installed in /tmp/wrsomeip (see Build instruction)
* someipDaemon is running (see Running someipDaemon)
* three terminals/consoles required

## Client side:
1. set someip env variables:<br>
export WRSOMEIP_APP_NAME=client<br>
export WRSOMEIP_CONFIG_PATH=/tmp/wrsomeip/etc/wrsomeip/wrsomeip.json

2. run client:<br>
/tmp/wrsomeip/bin/MethodClient

Note that delay in msecs before the client app startup can be introduced by passing argument: -d [delay in msecs]<br>
Console logging can be disabled by passing argument: -q ("quiet" mode), by default logging is enabled


## Server side:
1. set someip env variables:<br>
export WRSOMEIP_APP_NAME=server<br>
export WRSOMEIP_CONFIG_PATH=/tmp/wrsomeip/etc/wrsomeip/wrsomeip.json

2. run server:<br>
/tmp/wrsomeip/bin/MethodServer

Note that delay in msecs before the server app startup can be introduced by passing argument: -d [delay in msecs]<br>
Console logging can be disabled by passing argument: -q ("quiet" mode), by default logging is enabled


# Running manually test applications with event-based communication:

Can be done from any working directory

Test case consists of one client and one server application offering a single service.<br>
Test scenario uses event notification for communication between test applications.<br>
After the client detects that service is available, it subscribes to the server.<br>
Server sends a few event notifications to the client with varying payload.<br>
There are dedicated time limits for both service availability notification and events reception
which abort the client application when excceded.<br>
Service availability timeout will terminate the client when the server is started much too late (around one minute after the client).<br>
Events reception timeout will terminate the client a few seconds after successful service availability notification
when no expected number of events from the server is received (which indicates communication problem).<br>
Client and server applications can be started in any order, as synchronization mechanism for service usage is used on both sides.

## Prerequisites:
* test applications are compiled and installed in /tmp/wrsomeip (see Build instruction)
* someipDaemon is running (see Running someipDaemon)
* three terminals/consoles required

## Client side:
1. set someip env variables:<br>
export WRSOMEIP_APP_NAME=client<br>
export WRSOMEIP_CONFIG_PATH=/tmp/wrsomeip/etc/wrsomeip/wrsomeip.json

2. run client:<br>
/tmp/wrsomeip/bin/EventClient

Note that delay in msecs before the client app startup can be introduced by passing argument: -d [delay in msecs]<br>
Console logging can be disabled by passing argument: -q ("quiet" mode), by default logging is enabled


## Server side:
1. set someip env variables:<br>
export WRSOMEIP_APP_NAME=server<br>
export WRSOMEIP_CONFIG_PATH=/tmp/wrsomeip/etc/wrsomeip/wrsomeip.json

2. run server:<br>
/tmp/wrsomeip/bin/EventServer

Note that delay in msecs before the server app startup can be introduced by passing argument: -d [delay in msecs]<br>
Console logging can be disabled by passing argument: -q ("quiet" mode), by default logging is enabled


# Running test applications with the run_test.sh script:

Can be done from any working directory

Script executes a single test scenario with method-based or event-based client-server communication.<br>
By default no extra delay between client and server startup time is used, console logging is enabled
and method-based communication is used.<br>
Script parameters allow to introduce user-defined delay time, to disable logging and to select event mode.

## Prerequisites:
* test applications are compiled and installed in /tmp/wrsomeip (see Build instruction)
* someipDaemon is running (Running someipDaemon)

# Run test scenario:
run run_test.sh script located in folder .../path/to/PerformanceTest

For help use: run_test.sh -h

Script will open a new console for the server app and will use the current console for the client app.<br>
Test scenario succeeds when the client does not get blocked, does not abort nor fail on any assertion.<br>
Script displays exit status of test execution - either passed or failed.


# Running test applications with the run_performance_test.sh script:

Working directory is .../path/to/PerformanceTest<br>
Script executes repeatedly test scenario by calling run_test.sh with varying delay times.

## Prerequisites:
* test applications are compiled and installed in /tmp/wrsomeip (see Build instruction)

# Run test scenario:
* Method mode:<br>
./run_performance_test.sh

* Event mode:<br>
./run_performance_test.sh -e

* Quiet mode (without console logging):<br>
./run_performance_test.sh -q

* For help use:<br>
./run_performance_test.sh -h

Script starts someipDaemon in a new console and repeats the same test scenario.<br>
When any iteration fails, script interrupts execution and displays relevant status message
