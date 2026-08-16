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
	dlt-daemon-ext
	GIT_REPOSITORY    https://github.com/GENIVI/dlt-daemon.git
	# Git Tag for dlt-daemon v2.18.1
	GIT_TAG           1713e3913722d1222c968ca53326865d23a2b0ab
	# Disable online check of GIT Tag state and allow offline build
	UPDATE_DISCONNECTED ON
        # Make sure the relevant build flags are used for this as well.
        # This might need adaptions, esp. if the main project uses ABI-changing options.
        CMAKE_ARGS -DBUILD_SHARED_LIBS=ON
		-DWITH_MAN=OFF
		-DWTIH_DLT_ADAPTOR=OFF
		-DWITH_DLT_CONSOLE=OFF
		-DWITH_DLT_EXAMPLES=OFF
		-DWITH_DLT_SYSTEM=OFF
		-DWITH_DLT_DBUS=OFF
		-DWITH_DLT_TESTS=OFF
		-DWITH_DLT_KPI=OFF
	# Disable install step; we use it from the build location.
	INSTALL_COMMAND ""
	# Wrap download, configure and build steps in a script to log output
	LOG_DOWNLOAD ON
	LOG_CONFIGURE ON
	LOG_BUILD ON
)
ExternalProject_Get_Property(dlt-daemon-ext source_dir)
ExternalProject_Get_Property(dlt-daemon-ext binary_dir)

set(DLT_INCLUDE_DIRS ${source_dir}/include)

set(DLT_LIBRARIES_SHARED_LIB ${binary_dir}/src/lib/${CMAKE_SHARED_LIBRARY_PREFIX}dlt${CMAKE_SHARED_LIBRARY_SUFFIX})

# Without this, the INTERFACE_INCLUDE_DIRECTORIES below complains about a non-existent directory,
# because the existence check is done during configure time, ie. before the Dlt-daemon build has been done.
file(MAKE_DIRECTORY ${DLT_INCLUDE_DIRS})

find_package(Threads REQUIRED QUIET)

if(NOT TARGET Dlt::Dlt)
	add_library(Dlt::Dlt SHARED IMPORTED GLOBAL)
	set_target_properties(Dlt::Dlt PROPERTIES
		IMPORTED_LOCATION ${DLT_LIBRARIES_SHARED_LIB}
		INTERFACE_INCLUDE_DIRECTORIES "${DLT_INCLUDE_DIRS}"
		INTERFACE_LINK_LIBRARIES Threads::Threads
	)
	add_dependencies(Dlt::Dlt dlt-daemon-ext)
endif()
