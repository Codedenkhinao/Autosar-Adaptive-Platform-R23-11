cmake_minimum_required(VERSION 3.15)
get_filename_component(PROJECTNAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)
project(${PROJECTNAME} VERSION 1.0.0 LANGUAGES CXX)

include(AUTOSAR/apd)

set(PROC_NAME "sample_ts_consumer")

find_package(ara-tsync REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-exec-execution-client REQUIRED)
find_package(ara-log REQUIRED)
find_package(Threads REQUIRED)

set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

# Define source files
set(EXECUTABLE_SOURCE
    src/tsync_consumer.cpp
)

add_executable(${CMAKE_PROJECT_NAME} ${EXECUTABLE_SOURCE})

target_link_libraries(${CMAKE_PROJECT_NAME}
    ara::exec_execution_client
    ara::log
    ara::core
    Threads::Threads
    ara::tsync
    rt
)

# Install Binary
apd_install_app_executable(${CMAKE_PROJECT_NAME} ${CMAKE_PROJECT_NAME})

# Install Execution Manifest
set(EM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_MANIFEST_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})
