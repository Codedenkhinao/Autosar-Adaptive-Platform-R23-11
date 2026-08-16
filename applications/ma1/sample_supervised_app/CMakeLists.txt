cmake_minimum_required(VERSION 3.15)
project(sample_supervised_app VERSION 1.0.0 LANGUAGES CXX)

include(AUTOSAR/apd)

set(PROC_NAME "sample_supervised_app")

# Functional Cluster (APIs)
find_package(Threads REQUIRED)
find_package(ara-core REQUIRED)
find_package(ara-log REQUIRED)
find_package(ara-exec-execution-client REQUIRED)
find_package(ara-phm-client REQUIRED)

set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

set(APPLICATION_src
  ${PROJECT_SOURCE_DIR}/src/main.cpp
)

add_executable(${CMAKE_PROJECT_NAME} 
  ${APPLICATION_src}
)

target_link_libraries(${CMAKE_PROJECT_NAME} 
  ${CMAKE_THREAD_LIBS_INIT} 
  ara::log 
  ara::exec_execution_client 
  ara::core 
  ara::phm_client
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
  ${GEN_DEST}/includes/
)

apd_install_app_executable(${CMAKE_PROJECT_NAME} ${CMAKE_PROJECT_NAME})

set(EM_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_MANIFEST_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})