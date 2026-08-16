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


# Define default settings for compiler options, build type, etc.
include(CMakeDependentOption)
include(CMakeParseArguments)

macro(apd_defaults)

    # Set our preferred CMAKE_BUILD_TYPE.
    #
    # You can not simply use set(CMAKE_BUILD_TYPE ... CACHE ...) as CMake actually defaults
    # to a defined (but empty) value for CMAKE_BUILD_TYPE. Thus the override never takes
    # effect.
    #
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE "Debug" CACHE STRING
            "Choose the type of build, one of: Debug, Release, RelWithDebInfo, MinSizeRel"
            FORCE)
    endif()

    # We always want these flags enabled.
    # If any project really needs to disable one of these, they can do so by adding
    # the -Wno-* equivalent of these to their target's attributes, which then overrides
    # the earlier given flag.
    list(APPEND _apd_common_warning_flags
        -Wall
        -Wcast-align            # a pointer is cast such that the required alignment of the target is increased
        -Wcast-qual             # a pointer is cast so as to remove a type qualifier
        -Wdate-time             # warn when certain macros are encountered that prevent reproducible builds
        -Wdeprecated
        -Wdouble-promotion      # a "float" is implicitly promoted to "double"
        -Wextra
        -Wfloat-equal           # floating-point values are used in equality comparisons
        -Wformat=2              # check printf format strings
        -Wmissing-declarations  # a global function is defined without a previous declaration (probably missing "static")
        -Wmissing-include-dirs  # a user-supplied include directory does not exist
        -Wpedantic
        -Wredundant-decls       # anything is declared more than once in the same scope
        -Wshadow                # a local variable or type declaration shadows another variable, parameter, type, class member, ...
        -Wswitch-default        # a "switch" statement does not have a "default" case
        -Wundef                 # an undefined identifier is evaluated in an #if directive
        -Wuninitialized         # an automatic variable is used without first being initialized
        -Wunused                # an unused parameter, variable, function, label, local typedef, value is encountered
        )

    list(APPEND _apd_c_only_warning_flags
        -Wconversion            # implicit conversions that may alter a value
        -Winit-self             # an uninitialized variable is initialized with itselves
        -Wwrite-strings         # give string constants the type "const char[length]", and warn about loss of constness when copying
        -Wsign-conversion       # implicit conversions that may change the sign of an integer value
        -Wstrict-prototypes     # a function is declared or defined without specifying the argument types
        )

    list(APPEND _apd_cxx_only_warning_flags
        -Wctor-dtor-privacy     # a class seems unusable because all the constructors or destructors in that class are private
        -Wnon-virtual-dtor      # class has virtual functions and an accessible non-virtual destructor
        -Wold-style-cast        # an old-style (C-style) cast to a non-void type is used
        -Woverloaded-virtual    # a function declaration hides virtual functions from a base class
        -Wsign-promo            # overload resolution chooses a promotion from unsigned type to a signed type
        )

    set(c_and_gnu "$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:GNU>>")
    set(cxx_and_gnu "$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:GNU>>")
    set(c_or_cxx_and_gnu "$<OR:${c_and_gnu},${cxx_and_gnu}>")

    set(c_and_clang "$<AND:$<COMPILE_LANGUAGE:C>,$<C_COMPILER_ID:Clang>>")
    set(cxx_and_clang "$<AND:$<COMPILE_LANGUAGE:CXX>,$<CXX_COMPILER_ID:Clang>>")
    set(c_or_cxx_and_clang "$<OR:${c_and_clang},${cxx_and_clang}>")

    set(_cxx_like_gnu "$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>>")
    set(cxx_and_like_gnu "$<AND:$<COMPILE_LANGUAGE:CXX>,${_cxx_like_gnu}>")

    set(_c_like_gnu "$<OR:$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:Clang>>")
    set(c_and_like_gnu "$<AND:$<COMPILE_LANGUAGE:C>,${_c_like_gnu}>")

    set(c_or_cxx_and_like_gnu "$<OR:${c_and_like_gnu},${cxx_and_like_gnu}>")

    add_compile_options("$<${c_or_cxx_and_like_gnu}:${_apd_common_warning_flags}>")
    add_compile_options("$<${c_and_like_gnu}:${_apd_c_only_warning_flags}>")
    add_compile_options("$<${cxx_and_like_gnu}:${_apd_cxx_only_warning_flags}>")

    # Add some GCC-specific warning options
    add_compile_options("$<${c_or_cxx_and_gnu}:-Wsuggest-attribute=format>")
    add_compile_options("$<${c_or_cxx_and_gnu}:-Wsuggest-attribute=noreturn>")

    unset(_apd_cxx_only_warning_flags)
    unset(_apd_c_only_warning_flags)
    unset(_apd_common_warning_flags)

    # Parts of our code base are known to violate the Strict Aliasing Rule.
    add_compile_options("$<${c_or_cxx_and_like_gnu}:-fno-strict-aliasing>")

    # This is needed for full standards-compliant handling of static destructors.
    add_compile_options("$<${cxx_and_like_gnu}:-fuse-cxa-atexit>")

    # Let gcc emit extra code to check for buffer overflows, using a stack canary.
    add_compile_options("$<${c_or_cxx_and_gnu}:-fstack-protector-strong>")

    # Set full RELRO: make relocations section read-only, and avoid lazy binding.
    add_link_options("$<${c_or_cxx_and_like_gnu}:-Wl,-z,relro,-z,now>")

    # Standard settings
    #
    #   Disable GCC extensions (this is consistent with specifying -Wpedantic above)
    #   Define our preferred language variants
    #
    # We do not use the CACHE for these, as we do not want them overridden from the
    # command line.

    set(CMAKE_CXX_EXTENSIONS OFF)
    set(CMAKE_CXX_STANDARD 14)

    set(CMAKE_C_EXTENSIONS OFF)
    set(CMAKE_C_STANDARD 99)

    # When linking against Threads::Threads, we generally want to use -pthread for both compiling and linking.
    # This needs to be set before the first call to find_package(Threads), so we best do it here.
    set(THREADS_PREFER_PTHREAD_FLAG ON)

    # Introduce option for building the unit test executable by default.
    #
    # However, running the unit tests using docker or building
    # the documentation make target shall be user-defined
    option(ARA_ENABLE_TESTS "Enable unit testing" ON)
    option(ARA_RUN_TESTS "Enable running unit testing" OFF)
    option(ARA_ENABLE_DOXYGEN "Enables the documentation target" OFF)

    # Testing / Debugging
    cmake_dependent_option(ARA_ENABLE_DEBUG "Enable debug for docker target" OFF
        "ARA_RUN_TESTS" OFF)
    message(STATUS "option ARA_ENABLE_TESTS=" ${ARA_ENABLE_TESTS})
    message(STATUS "option ARA_RUN_TESTS=" ${ARA_RUN_TESTS})
    message(STATUS "option ARA_ENABLE_DEBUG=" ${ARA_ENABLE_DEBUG} " (depends on ARA_RUN_TESTS)")

    if(ARA_RUN_TESTS)
        # Enable running tests inside docker container
        # If ARA_ENABLE_DEBUG is ON and CMAKE_BUILD_TYPE is Debug or RelWithDebInfo
        # a gdbserver target will be created
        include(AUTOSAR/docker)
        docker_setup_container()
    endif()

    # APD Applications are installed under the /opt directory (typically
    # /opt/${PROJECT_NAME}/bin and /opt/${PROJECT_NAME}/etc) and this is
    # where Execution Manager looks for them.
    #
    # This means we need to use absolute paths: the implicit
    # ${CMAKE_INSTALL_PREFIX}/opt won't work.
    #
    # To avoid hard-coding this into every CMake script which installs an
    # application, we define the path here. we use the CACHE to allow it
    # to be overridden from the command line or from Yocto (via OECMAKE_EXTRA).
    #
    # Apps then install to ${APD_APP_INSTALL_PREFIX}/${PROJECT_NAME}/bin
    #
    set(APD_APP_INSTALL_PREFIX /opt CACHE PATH "Default installation root for applications")

    # APD Machine artifacts are installed under the /etc/machine_artifacts directory 
    # (typically /etc/machine_artifacts and this is where Execution Manager looks for them.
    #
    # This location is the same for every machine.
    #
    # To avoid hard-coding this into every CMake script which installs
    # machine artifacts, we define the path here. we use the CACHE to allow it
    # to be overridden from the command line or from Yocto (via OECMAKE_EXTRA).
    #
    set(APD_MACHINE_ARTIFACTS_INSTALL_PREFIX /etc/machine_artifacts CACHE PATH "Default installation root for machine artifacts")

    # An APD extension to GNUInstallDirs
    set(APD_CMAKE_INSTALL_BINTESTDIR "bintest" CACHE PATH "Standard installation path for unit tests")
endmacro()

# Define a test, suitable for execution with CTest, either natively, or via Docker
#
# test_name is the name of test target (and is expected to equal its filename)
#
function(apd_add_test test_name)
    set(multiValueArgs SOURCES LIBS INCLUDES DEFINITIONS OPTIONS)
    cmake_parse_arguments(_test "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    if(NOT _test_SOURCES)
        message(FATAL_ERROR "Error adding test ${test_name}: No SOURCES specified.")
    endif()

    # Define test target
    add_executable(${test_name} ${_test_SOURCES})
    target_include_directories(${test_name} PRIVATE ${_test_INCLUDES})
    target_compile_options(${test_name} PRIVATE ${_test_OPTIONS})
    target_compile_definitions(${test_name} PRIVATE ${_test_DEFINITIONS})
    target_link_libraries(${test_name}
        PRIVATE
            ${_test_LIBS}
            ${GMOCK}
            GTest::Main
            Threads::Threads
    )

    if(ARA_RUN_TESTS)
        message(STATUS "Adding Docker-based test ${test_name}")
        docker_exec_test(${test_name} ${CMAKE_CURRENT_BINARY_DIR})
    else()
        message(STATUS "Adding test ${test_name}")
        add_test(NAME ${test_name} COMMAND ${test_name})
    endif()

    # Install test
    install(TARGETS ${test_name}
            DESTINATION ${APD_CMAKE_INSTALL_BINTESTDIR}
            COMPONENT test
            OPTIONAL
    )
endfunction()

# Install an APD application executable to the correct place in the image
#
# APD_APP_NAME is the directory name to use under /opt
# APD_TARGET is the target name used in the add_executable call
#
function(apd_install_app_executable APD_APP_NAME APD_TARGET)
    install(TARGETS ${APD_TARGET}
            RUNTIME
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/bin
    )
endfunction()

# Install an APD com manifest to the correct place in the image
#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as com_manifest.json
#
function(apd_install_app_com_manifest APD_APP_NAME MANIFEST_FILE)
    install(FILES ${MANIFEST_FILE}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/etc
            RENAME CM_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD application manifest to the correct place in the image
#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as MANIFEST.json
#
function(apd_install_app_execution_manifest APD_APP_NAME MANIFEST_FILE)
    install(FILES ${MANIFEST_FILE}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/etc
            RENAME EM_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD persistency manifest to the correct place in the image
#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as persistency_manifest.json
#
function(apd_install_app_persistency_manifest APD_APP_NAME MANIFEST_FILE)
    install(FILES ${MANIFEST_FILE}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/etc
            RENAME PER_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD communication manifest to the correct place in the image

#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as service_instance_manifest.json
#
function(apd_install_app_service_instance_manifest APD_APP_NAME MANIFEST_FILE)
    install(FILES ${MANIFEST_FILE}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/etc
            RENAME SI_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD platform health manifest to the correct place in the image

#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as PHM_MANIFEST.json
#
function(apd_install_app_phm_manifest MACHINE_PHM_CONFIG_MANIFEST_FILE)
    message(STATUS "destination: ${APD_MACHINE_ARTIFACTS_INSTALL_PREFIX} file: ${MACHINE_PHM_CONFIG_MANIFEST_FILE}")
    install(FILES ${MACHINE_PHM_CONFIG_MANIFEST_FILE}
            DESTINATION ${APD_MACHINE_ARTIFACTS_INSTALL_PREFIX}
            RENAME PHM_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD Time Syncronize manifest to the correct place in the image

#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as TS_MANIFEST.json
#
function(apd_install_app_ts_manifest MACHINE_TS_CONFIG_MANIFEST_FILE)
    message(STATUS "destination: ${APD_MACHINE_ARTIFACTS_INSTALL_PREFIX} file: ${MACHINE_TS_CONFIG_MANIFEST_FILE}")
    install(FILES ${MACHINE_TS_CONFIG_MANIFEST_FILE}
            DESTINATION ${APD_MACHINE_ARTIFACTS_INSTALL_PREFIX}
            RENAME TS_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD log trace manifest to the correct place in the image

#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as LT_MANIFEST.json
#
function(apd_install_app_log_trace_manifest APD_APP_NAME MANIFEST_FILE)
    install(FILES ${MANIFEST_FILE}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/etc
            RENAME LT_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an APD service to signal manifest to the correct place in the image

#
# APD_APP_NAME is the directory name to use under /opt
# MANIFEST_FILE is the name of the json file to be installed
#
# The MANIFEST file will always be installed as S2S_MANIFEST.json
#
function(apd_install_app_service_to_signal_manifest APD_APP_NAME MANIFEST_FILE)
    install(FILES ${MANIFEST_FILE}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/etc
            RENAME S2S_MANIFEST.json
            PERMISSIONS OWNER_READ GROUP_READ WORLD_READ
    )
endfunction()

# Install an additional file for an APD application
#
# Install one or more files associated with an APD application
#
# APD_APP_NAME is the directory name to use under /opt
#
# DIR_NAME is the (bare) name of the subdirectory below /opt. Typical values
# are "var" "run" or "vsomeip"
#
# FILE_NAME is the path to one or more files to be installed. If more than one
# file name is supplied, it must be in the form of a CMake list. This can be achieved
# by simply enclosing the list in quotes, e.g.
#
#     apd_install_app_file( MyApp var "file1 file2 file3")
#
function(apd_install_app_file APD_APP_NAME DIR_NAME FILE_NAME)
    install(FILES ${FILE_NAME}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/${DIR_NAME}
    )
endfunction()

# Install an additional file for an APD application and rename it
#
# Install one file associated with an APD application and rename it. This can because
# used to install generated files with "strange" filenames using a simpler name.
#
# APD_APP_NAME is the directory name to use under /opt
#
# DIR_NAME is the (bare) name of the subdirectory below /opt. Typical values
# are "var" "run" or "vsomeip"
#
# FILE_NAME is the path to one files to be installed.
#
# RENAME_NAME is the new name of the file.
#
function(apd_install_app_file_rename APD_APP_NAME DIR_NAME FILE_NAME RENAME_NAME)
    install(FILES ${FILE_NAME}
            DESTINATION ${APD_APP_INSTALL_PREFIX}/${APD_APP_NAME}/${DIR_NAME}
            RENAME ${RENAME_NAME}
    )
endfunction()

# Everyone needs the default settings

apd_defaults()
