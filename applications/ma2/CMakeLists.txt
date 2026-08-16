cmake_minimum_required(VERSION 3.15)

project(apl C CXX)

if (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
	set(CMAKE_INSTALL_PREFIX "/sysroot" CACHE STRING "Install location" FORCE)
endif()

list(APPEND CMAKE_MODULE_PATH ${CMAKE_INSTALL_PREFIX}/share/cmake-${CMAKE_MAJOR_VERSION}.${CMAKE_MINOR_VERSION}/Modules)

include(GNUInstallDirs)
include(AUTOSAR/apd)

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
            -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
			-DGEN_DEST=${GEN_DEST}
	)
	if (${ARGC} GREATER 2)
		message("Adding dependencies: ${APD_NAME} -> ${ARGN}")
		ExternalProject_Add_StepDependencies(${APD_NAME} build ${ARGN})
	endif()
endfunction()

option(TARGET_BUILD "Build target" "allapp")
message(STATUS "**********TARGET_BUILD = ${TARGET_BUILD}**********")
message(STATUS "**********CMAKE_BUILD_TYPE = ${CMAKE_BUILD_TYPE}**********")

# COMMON
if (TARGET_BUILD STREQUAL "allapp")
	apd_add_external_project(apl_artifacts          artifacts)
endif()

# AA
# if (TARGET_BUILD STREQUAL "allapp" OR TARGET_BUILD STREQUAL "sample_ts_consumer")
# 	apd_add_external_project(apl_sample_ts_consumer	sample_ts_consumer)
# endif()

# if (TARGET_BUILD STREQUAL "allapp" OR TARGET_BUILD STREQUAL "sample_fusion")
# 	apd_add_external_project(apl_sample_fusion		sample_fusion)
# endif()
