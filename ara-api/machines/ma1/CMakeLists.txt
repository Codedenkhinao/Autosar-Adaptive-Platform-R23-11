#  --------------------------------------------------------------------------
#  |              _    _ _______     .----.      _____         _____        |
#  |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
#  |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
#  |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
#  |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
#  |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
#  |                              . _ _  .                                  |
#  --------------------------------------------------------------------------
#
#  All Rights Reserved.
#  Any use of this source code is subject to a license agreement with the
#  AUTOSAR development cooperation.
#  More information is available at www.autosar.org.
#
#  Disclaimer
#
#  This work (specification and/or software implementation) and the material
#  contained in it, as released by AUTOSAR, is for the purpose of information
#  only. AUTOSAR and the companies that have contributed to it shall not be
#  liable for any use of the work.
#
#  The material contained in this work is protected by copyright and other
#  types of intellectual property rights. The commercial exploitation of the
#  material contained in this work requires a license to such intellectual
#  property rights.
#
#  This work may be utilized or reproduced without any modification, in any
#  form or by any means, for informational purposes only. For any other
#  purpose, no part of the work may be utilized or reproduced, in any form
#  or by any means, without permission in writing from the publisher.
#
#  The work has been developed for automotive applications only. It has
#  neither been developed, nor tested for non-automotive applications.
#
#  The word AUTOSAR and the AUTOSAR logo are registered trademarks.
#  --------------------------------------------------------------------------

cmake_minimum_required(VERSION 3.15)

project(apd C CXX)

# ---- User-configurable options; override these with -D... on the command-line.

# Use the currently recommended way to set a default value for CMAKE_INSTALL_PREFIX; this
# does have limitations (see CMake issue 21242), but they don't matter much for us here.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "/sysroot" CACHE STRING "Install location" FORCE)
endif()

# Allow to build the unit tests as well.
set(ARA_ENABLE_TESTS Off CACHE BOOL "Build the unit tests as well")

# ---- Internal definitions, do not touch.

# This is for the apd.cmake, which is needed by all our modules.
# We install it to this location, so let's make it accessible to all.
list(APPEND CMAKE_MODULE_PATH ${CMAKE_INSTALL_PREFIX}/share/cmake-${CMAKE_MAJOR_VERSION}.${CMAKE_MINOR_VERSION}/Modules)

# These are for the PkgConfig module
list(APPEND CMAKE_PREFIX_PATH /usr/local/jansson)
list(APPEND CMAKE_PREFIX_PATH /usr/local/dlt)
list(APPEND CMAKE_PREFIX_PATH /usr/local/rapidjson)

# These are for finding GTest and GMock
set(GTEST_ROOT /usr/local/gtest)
list(APPEND CMAKE_LIBRARY_PATH /usr/local/gtest/lib)

# CMake's usual "list" separation with ";" does not work when passing on to ExternalProject
string(REPLACE ";" "%" CMAKE_MODULE_PATH_FIXED "${CMAKE_MODULE_PATH}")
string(REPLACE ";" "%" CMAKE_PREFIX_PATH_FIXED "${CMAKE_PREFIX_PATH}")
string(REPLACE ";" "%" CMAKE_LIBRARY_PATH_FIXED "${CMAKE_LIBRARY_PATH}")


set(APD_APP_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}/opt")
set(NO_REFERENCE_CHECKING 1)


include(ExternalProject)

message("Start configuring top level project : ${PROJECT_NAME}")
message("Generating using CMake version: " ${CMAKE_MAJOR_VERSION} "." ${CMAKE_MINOR_VERSION} "." ${CMAKE_PATCH_VERSION})

function(apd_add_external_project APD_NAME APD_PATH)
    ExternalProject_Add(${APD_NAME}
        SOURCE_DIR ${PROJECT_SOURCE_DIR}/${APD_PATH}
        LIST_SEPARATOR %
        BUILD_ALWAYS 1
        CMAKE_ARGS
            --no-warn-unused-cli
            -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
            -DCMAKE_MODULE_PATH=${CMAKE_MODULE_PATH_FIXED}
            -DCMAKE_PREFIX_PATH=${CMAKE_PREFIX_PATH_FIXED}
            -DCMAKE_LIBRARY_PATH=${CMAKE_LIBRARY_PATH_FIXED}
            -DGTEST_ROOT=${GTEST_ROOT}
            -DARA_ENABLE_TESTS=${ARA_ENABLE_TESTS}
            -DAPD_APP_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}/opt
            -DNO_REFERENCE_CHECKING=1
            -DBUILD_SHARED_LIBS=ON
            -DCMAKE_POSITION_INDEPENDENT_CODE=ON
            -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
            -DGEN_DEST=${GEN_DEST}
    )
    if (${ARGC} GREATER 2)
        message("Adding dependencies: ${APD_NAME} -> ${ARGN}")
        ExternalProject_Add_StepDependencies(${APD_NAME} build ${ARGN})
    endif()
endfunction()

# Define "wrapper targets" for all our modules, including their dependencies.

# apd_add_external_project(apd_ara_gen                  apd/ara-gen               apd_cmake_modules)
# apd_add_external_project(apd_arxmls                   apd/arxmls)
apd_add_external_project(apd_cmake_modules            ../../apd/apd-cmake-modules)
# apd_add_external_project(apd_common_machine_arxmls    ${apd_machine}/machines/common)
apd_add_external_project(apd_crc                      ../../apd/crc                   apd_cmake_modules)
# apd_add_external_project(ara_adi_sensoritf_arxmls     adi/sensoritf/arxmls      apd_cmake_modules
#                                                                                 ara_core_types)
# if(TARGET_MACHINE STREQUAL "MinimalMachine")
# # otherwise use the ones from sample-applications
#     apd_add_external_project(apd_machine_app_arxmls       ${apd_machine}/applications/)
#     apd_add_external_project(apd_machine_artifacts        ${apd_machine}/machines/MinimalMachine                    apd_ara_gen
#                                                                                                                     apd_arxmls
#                                                                                                                     apd_common_machine_arxmls
#                                                                                                                     apd_machine_app_arxmls
#                                                                                                                     apd_machine_arxmls
#                                                                                                                     apd_machine_interfaces_arxmls
#                                                                                                                     apd_machine_network_arxmls)
#     apd_add_external_project(apd_machine_arxmls           ${apd_machine}/machines/MinimalMachine/model)
#     apd_add_external_project(apd_machine_interfaces_arxmls    ${apd_machine}/interfaces                             apd_cmake_modules)
#     apd_add_external_project(apd_machine_network_arxmls   ${apd_machine}/network                                    apd_cmake_modules)
# endif()
apd_add_external_project(apd_manifestreader           ../../apd/manifestreader        apd_cmake_modules
                                                                                      ara_core_types)
apd_add_external_project(apd_platform                 ../../apd/platform              apd_cmake_modules)
# apd_add_external_project(apd_rest                     ../../apd/rest                  ara_log)
apd_add_external_project(apd_rng                      ../../apd/rng                   apd_cmake_modules)
apd_add_external_project(apd_testutils                ../../apd/testutils             apd_cmake_modules)
apd_add_external_project(apd_wrapper                  ../../apd/wrapper               apd_cmake_modules
                                                                                      ara_exec)
apd_add_external_project(apd_wrsomeip                 ../../apd/wrsomeip              apd_cmake_modules
                                                                                      ara_com_libe2e)
apd_add_external_project(ara_com                      ../../com                       apd_manifestreader
                                                                                      apd_wrsomeip
                                                                                      ara_com_libe2exf
                                                                                      ara_core_types)
apd_add_external_project(ara_com_libe2e               ../../com/libe2e                ara_core_types
                                                                                      apd_crc)
apd_add_external_project(ara_com_libe2exf             ../../com/libe2exf              ara_com_libe2e
                                                                                      ara_log)
apd_add_external_project(ara_core_core                ../../core/core                 apd_manifestreader
                                                                                      ara_core_types
                                                                                      ara_log)
apd_add_external_project(ara_core_types               ../../core/core-types           apd_testutils)
# apd_add_external_project(ara_diag_arxmls              diag/arxmls               apd_cmake_modules)
# apd_add_external_project_with_extra_cmake(ara_diag_diagnostic_manager  diag/diagnostic-manager   "-DPLUGIN_dcm_calculator_plugin_typed=ON;-DBUILD_PAADS_TESTS=ON;-DPLUGIN_dcm_calculator_plugin_typed_ENABLE_TESTS=OFF"
#                                                                                 apd_ara_gen
#                                                                                 apd_arxmls
#                                                                                 apd_rng
#                                                                                 ara_com
#                                                                                 ara_core_types
#                                                                                 ara_diag_arxmls
#                                                                                 ara_exec
#                                                                                 ara_log)
apd_add_external_project(ara_exec                     ../../exec                      apd_manifestreader
                                                                                      ara_core_core
                                                                                      ara_core_types
                                                                                      ara_log
                                                                                      apd_crc)
# apd_add_external_project(ara_iam                      ../../iam                       apd_manifestreader
#                                                                                       ara_core_types
#                                                                                       ara_exec
#                                                                                       ara_log)
apd_add_external_project(ara_log                      ../../log                       ara_core_types)
apd_add_external_project(ara_per                      ../../per                       apd_crc
                                                                                      apd_manifestreader
                                                                                      ara_core_core
                                                                                      ara_core_types
                                                                                      ara_log)
# apd_add_external_project(ara_phm                      ../../phm                       ara_core_core
#                                                                                       apd_manifestreader
#                                                                                       ara_exec
#                                                                                       ara_log)
# apd_add_external_project(ara_tsync                    ../../tsync                     ara_core_types)
# apd_add_external_project(ara_tsync_daemon             ../../tsync/ptp                 apd_manifestreader
#                                                                                       ara_core_core
#                                                                                       ara_exec
#                                                                                       ara_log
#                                                                                       ara_tsync)
apd_add_external_project(ara_ucm_dpduapi              ../../ucm/dpduapi               ara_core_types
                                                                                      ara_log)
apd_add_external_project(ara_ucm_native               ../../ucm/ara_ucm_native)
apd_add_external_project(ara_ucm_certs                ../../ucm/certs)
apd_add_external_project(ara_ucm_pkgmgr               ../../ucm/pkgmgr                ara_core_core
                                                                                      ara_exec
                                                                                      ara_per
                                                                                      ara_com
                                                                                      ara_ucm_ucmlibs)
apd_add_external_project(ara_ucm_ucmlibs              ../../ucm/ucmlibs               ara_com
                                                                                      ara_core_types
                                                                                      ara_per
                                                                                      ara_log)
apd_add_external_project(ara_ucm_vpkgmgr              ../../ucm/vpkgmgr               ara_core_core
                                                                                      ara_com
                                                                                      ara_per
                                                                                      ara_exec
                                                                                      ara_ucm_ucmlibs
                                                                                      ara_ucm_native)

apd_add_external_project(state_manager                ../../../applications/cmn/StateManager        ara_com
                                                                                                    ara_core_core
                                                                                                    ara_core_types
                                                                                                    ara_exec
                                                                                                ara_log) 

apd_add_external_project(smtool                		  ../../../applications/cmn/smtool        	ara_com
																					   			ara_core_core
																					  	 		ara_core_types) 

apd_add_external_project(routingmanagerd              ../../../applications/cmn/routingmanagerd ara_exec
																					   			ara_core_core
																					  	 		ara_core_types
																								ara_log) 
