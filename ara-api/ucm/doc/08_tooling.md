Demonstrator tooling
=================================================

# Package generation tooling {#package_generator}

## Usage from CMake {#package_cmake}

A CMake module is provided to help generating a software package for
the APD. The module code is located in
[ara-api](../../../../ara-api/ucm/ara_ucm_native/files/cmake/ara-ucm.cmake). It
provides the function add_software_package(), the following code
snippet provides an example use from swcl_sample. In the top level [CMakeLists](../../../../sample-applications/ucm_examples/swcl_sample/CMakeLists.txt) the macro is imported:

```cmake
# ara::ucm macros
find_package(ara-ucm REQUIRED)
```

In the src level [CMakeLists](../../../../sample-applications/ucm_examples/swcl_sample/src/CMakeLists.txt) the macro is used like this:

```cmake
add_software_package(
    SWP_TARGET ${APP_EXECUTABLE}
    PACKAGE_NAME ${APP_NAME}
    PACKAGE_VERSION "1.0.0"
    ACTION_TYPE "Install"
    APP_MANIFEST "${CMAKE_SOURCE_DIR}/files/MANIFEST.json"
)
```

It packages everything that `make install` creates. Build with these commands

```bash
source /opt/apd/R22-11/environment-setup-core2-32-poky-linux
mkdir -p ~/AUTOSAR/build
cd ~/AUTOSAR/build/
cmake ~/AUTOSAR/sample-applications/applications/UCM_SwclSample/
make
```

Calling make in the build directory generates the project and also the software
package. Output should be something like this:

```log
-- Toolchain file defaulted to '/opt/apd/R22-11/sysroots/x86_64-pokysdk-linux/usr/share/cmake/OEToolchainConfig.cmake'
-- The CXX compiler identification is GNU 9.3.0
-- Check for working CXX compiler: /opt/apd/R22-11/sysroots/x86_64-pokysdk-linux/usr/bin/i686-poky-linux/i686-poky-linux-g++
-- Check for working CXX compiler: /opt/apd/R22-11/sysroots/x86_64-pokysdk-linux/usr/bin/i686-poky-linux/i686-poky-linux-g++ -- works
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- Detecting CXX compile features
-- Detecting CXX compile features - done
-- option ARA_ENABLE_TESTS=ON
-- option ARA_RUN_TESTS=OFF
-- option ARA_ENABLE_DEBUG=OFF (depends on ARA_RUN_TESTS)
-- Importing Dependencies
-- Found PkgConfig: /opt/apd/R22-11/sysroots/x86_64-pokysdk-linux/usr/bin/pkg-config (found version "0.29.2")
-- Checking for one of the modules 'RapidJSON'
-- Looking for C++ include pthread.h
-- Looking for C++ include pthread.h - found
-- Performing Test CMAKE_HAVE_LIBC_PTHREAD
-- Performing Test CMAKE_HAVE_LIBC_PTHREAD - Failed
-- Check if compiler accepts -pthread
-- Check if compiler accepts -pthread - yes
-- Found Threads: TRUE
-- Found Boost: /opt/apd/R22-11/sysroots/core2-32-poky-linux/usr/lib/cmake/Boost-1.72.0/BoostConfig.cmake (found version "1.72.0")
-- Checking for one of the modules 'automotive-dlt;2.16'
-- Stripping excess 'dlt' path element from PkgConfig::DLT include path '/opt/apd/R22-11/sysroots/core2-32-poky-linux/usr/include/dlt'
-- Found PythonInterp: /opt/apd/R22-11/sysroots/x86_64-pokysdk-linux/usr/bin/python3 (found suitable version "3.8.12", minimum required is "3.5")
-- add_process_artifacts: aragen --list-files passed
CMake Warning at /opt/apd/R22-11/sysroots/core2-32-poky-linux/usr/lib/cmake/ara-ucm/ara-ucm.cmake:76 (message):
  add_software_package: Missing or invalid APP_PER
Call Stack (most recent call first):
  src/CMakeLists.txt:122 (add_software_package)


-- Sample swcl will be installed to /var/lib/apd_ucm/swcls, change by setting UCM_SWCL_DIR
-- Configuring done
-- Generating done
-- Build files have been written to: /home/user/AUTOSAR/build

Scanning dependencies of target SwclSample
[ 25%] Building CXX object src/CMakeFiles/SwclSample.dir/main.cpp.o
[ 50%] Linking CXX executable SwclSample
[ 50%] Built target SwclSample
Scanning dependencies of target swp
[ 75%] Generating SwclSample_1.0.0_Install.zip
Creating SwclSample_1.0.0_Install.zip
  adding: SWPKG_MANIFEST.json (deflated 38%)
  adding: SWPKG_MANIFEST.sig (stored 0%)
  adding: SWCL_MANIFEST.json (deflated 40%)
  adding: SWCL_MANIFEST.sig (stored 0%)
  adding: SwclSample/ (stored 0%)
  adding: SwclSample/var/ (stored 0%)
  adding: SwclSample/etc/ (stored 0%)
  adding: SwclSample/etc/MANIFEST.json (deflated 62%)
  adding: SwclSample/bin/ (stored 0%)
  adding: SwclSample/bin/SwclSample (deflated 67%)
[ 75%] Built target swp
Scanning dependencies of target SwclSampleProcessGenerated
[100%] Generating SwclSampleProcessGenerated.stamp
[100%] Built target SwclSampleProcessGenerated
```

In the above case the Software Package is then created as `~/AUTOSAR/build/src/swcl_sample_1.0.0_Install.zip`.

## Usage from bitbake {#package_bitbake}

CMake projects including the above snippets automatically create a SWP in
their bitbake build directory as it is part of the `make all` instruction.

The SWP zip file is copied to the deploy directory by the `do_deploy` step in
[SWPKG class](../../../../yocto-layers/meta-ara/classes/apd_ucm_swpkg.bbclass).
An example can be seen in recipe
[ucm-swcl-sample.bb](../../../../yocto-layers/meta-ara/recipes-ara/sample-applications/ucm-swcl-sample.bb)
which inherits the class and thus copies the SWP archive to
`build/tmp/deploy/images/qemux86/autosar-swp/ucm-swcl-sample-1.0`
in the deploy step.

# Vehicle Package generation tooling {#Vehicle_package_generator}
The format for the Vehicle Package is as follows 

\image latex vehicle-package-format.pdf "Vehicle Package format" width=14cm

The flowchart illustrates the procedure for generating the vehicle package:
\htmlonly
![Vehicle Package Generation](images/vehicle-package-generation.svg)
\endhtmlonly
\image latex vehicle-package-generation.pdf "Vehicle Package Generation" width=10cm


## Validation of the Vehicle Package
All certificates and keys associated with UCM will be placed in the `/usr/share/ara-ucm` directory. Upon receiving the VehiclePackage, VPM will perform validation according to the following flowchart."
\htmlonly
![Vehicle Package Validation](images/vehicle-package-validation.svg)
\endhtmlonly
\image latex vehicle-package-validation.pdf "Vehicle Package Validation" width=16cm



## Usage from CMake {#vehicle_package_cmake}

A CMake module is provided to help generating a Vehicle package for
the APD. The module code is located in
[ara-api](../../../../ara-api/ucm/ara_ucm_native/files/cmake/ara-ucm.cmake). It
provides the function `generate_vehicle_package()`, the following code
snippet provides an example use from UCM_ota_client. In the top level [CMakeLists](../../../../sample-applications/applications/UCM_ota_client/CMakeLists.txt) the macro is imported:

```cmake
# ara::ucm macros
find_package(ara-ucm REQUIRED)
```

In the src level [CMakeLists](../../../../sample-applications/ucm_examples/UCM_ota_client/CMakeLists.txt) the macro is used like this:

```cmake
generate_vehicle_package(
    MAJOR_VERSION 1
    MINOR_VERSION 0
    CERTIFICATE_FILES ${OEMSUBCA_CRT} ${INTEGRATOR_CRT}
    ARXML_INPUT ${CMAKE_CURRENT_SOURCE_DIR}/files/test/vehiclepackage/campaign1/ucm_vpm_simple.arxml
    PRIVATE_KEY ${INTEGRATOR_KEY}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
```




