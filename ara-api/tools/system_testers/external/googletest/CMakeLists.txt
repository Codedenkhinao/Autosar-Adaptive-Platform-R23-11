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

ExternalProject_Add(
	googletest-ext
	GIT_REPOSITORY    https://github.com/google/googletest.git
	# Git Tag for googletest version release 1.8.0
	GIT_TAG           ec44c6c1675c25b9827aacd08c02433cccde7780
	# Disable online check of GIT Tag state and allow offline build
	UPDATE_DISCONNECTED ON
	# Make sure the relevant build flags are used for this as well.
	# This might need adaptions, esp. if the main project uses ABI-changing options.
	CMAKE_ARGS -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
		-DCMAKE_POSITION_INDEPENDENT_CODE=${CMAKE_POSITION_INDEPENDENT_CODE}
		-Dgtest_force_shared_crt=ON
	# Disable install step; we use it from the build location.
	INSTALL_COMMAND ""
	# Wrap download, configure and build steps in a script to log output
	LOG_DOWNLOAD ON
	LOG_CONFIGURE ON
	LOG_BUILD ON
)
ExternalProject_Get_Property(googletest-ext source_dir)
ExternalProject_Get_Property(googletest-ext binary_dir)

set(GTEST_INCLUDE_DIRS ${source_dir}/googletest/include)
set(GTEST_LIBRARIES ${binary_dir}/googlemock/gtest/${CMAKE_STATIC_LIBRARY_PREFIX}gtest${CMAKE_STATIC_LIBRARY_SUFFIX})
set(GTEST_MAIN_LIBRARIES ${binary_dir}/googlemock/gtest/${CMAKE_STATIC_LIBRARY_PREFIX}gtest_main${CMAKE_STATIC_LIBRARY_SUFFIX})

set(GMOCK_INCLUDE_DIRS ${source_dir}/googlemock/include)
set(GMOCK_LIBRARIES ${binary_dir}/googlemock/${CMAKE_STATIC_LIBRARY_PREFIX}gmock${CMAKE_STATIC_LIBRARY_SUFFIX})
set(GMOCK_MAIN_LIBRARIES ${binary_dir}/googlemock/${CMAKE_STATIC_LIBRARY_PREFIX}gmock_main${CMAKE_STATIC_LIBRARY_SUFFIX})

# Without this, the INTERFACE_INCLUDE_DIRECTORIES below complains about a non-existent directory,
# because the existence check is done during configure time, ie. before the GTest build has been done.
file(MAKE_DIRECTORY ${GTEST_INCLUDE_DIRS})
file(MAKE_DIRECTORY ${GMOCK_INCLUDE_DIRS})

find_package(Threads REQUIRED QUIET)

if(NOT TARGET GTest::GTest)
	add_library(GTest::GTest STATIC IMPORTED GLOBAL)
	set_target_properties(GTest::GTest PROPERTIES
		IMPORTED_LOCATION ${GTEST_LIBRARIES}
		INTERFACE_INCLUDE_DIRECTORIES "${GTEST_INCLUDE_DIRS}"
		INTERFACE_LINK_LIBRARIES Threads::Threads
	)
	add_dependencies(GTest::GTest googletest-ext)
endif()

if(NOT TARGET GTest::Main)
	add_library(GTest::Main STATIC IMPORTED GLOBAL)
	set_target_properties(GTest::Main PROPERTIES
		IMPORTED_LOCATION ${GTEST_MAIN_LIBRARIES}
		INTERFACE_LINK_LIBRARIES GTest::GTest
	)
	add_dependencies(GTest::Main googletest-ext)
endif()

if(NOT TARGET GMock::GMock)
	add_library(GMock::GMock STATIC IMPORTED GLOBAL)
	set_target_properties(GMock::GMock PROPERTIES
		IMPORTED_LOCATION ${GMOCK_LIBRARIES}
		INTERFACE_INCLUDE_DIRECTORIES "${GMOCK_INCLUDE_DIRS}"
		INTERFACE_LINK_LIBRARIES GTest::GTest
	)
	add_dependencies(GMock::GMock googletest-ext)
endif()

if(NOT TARGET GMock::Main)
	add_library(GMock::Main STATIC IMPORTED GLOBAL)
	set_target_properties(GMock::Main PROPERTIES
		IMPORTED_LOCATION ${GMOCK_MAIN_LIBRARIES}
		INTERFACE_LINK_LIBRARIES GMock::GMock
	)
	add_dependencies(GMock::Main googletest-ext)
endif()
