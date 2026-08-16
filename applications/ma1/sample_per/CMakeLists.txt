
cmake_minimum_required(VERSION 3.15)
get_filename_component(PROJECTNAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)
project(${PROJECTNAME} VERSION 1.0.0 LANGUAGES CXX)

set(PROC_NAME "sample_per")
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

include(GNUInstallDirs)
include(AUTOSAR/apd)

find_package(Threads REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-per REQUIRED)
find_package(ara-log REQUIRED)
find_package(ara-exec-execution-client REQUIRED)

# Define source files
set(EXECUTABLE_SOURCE
    ${PROJECT_SOURCE_DIR}/src/main.cpp
)

add_executable(${CMAKE_PROJECT_NAME} ${EXECUTABLE_SOURCE})

target_link_libraries(${CMAKE_PROJECT_NAME}
    Threads::Threads    
    ara::log
    ara::core
    ara::exec_execution_client
    ara::ara_keyvaluestorage
)

# Install Binary
apd_install_app_executable(${CMAKE_PROJECT_NAME} ${CMAKE_PROJECT_NAME})

# Install Execution Manifest
set(EM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_MANIFEST_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})

set(PER_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_PER_MANIFEST.json)
apd_install_app_persistency_manifest(${CMAKE_PROJECT_NAME} ${PER_MANIFEST_FILENAME})

install(FILES ${PROJECT_SOURCE_DIR}/files/PerKvsDemo.json PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION opt/${PROC_NAME}/var)