
set(APP_NAME package_manager)
set(APP_EXECUTABLE ${APP_NAME})
set(PROC_NAME package_manager)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})
set(MACHINE_NAME ma1)
set(VSOMEIP_CONFIG_FILENAME ${GEN_DEST}/machines/vsomeip/${MACHINE_NAME}_vsomeip.json)
set(EM_CONFIG_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
set(SI_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_SI_MANIFEST.json)

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(MAIN_src
    ${PROJECT_SOURCE_DIR}/src/main.cpp)

set(PROJECT_SOURCES
    ${PROJECT_SOURCE_DIR}/src/adaptive_application.cpp
    ${PROJECT_SOURCE_DIR}/src/package_management_application.cpp
    ${PROJECT_SOURCE_DIR}/src/software_package_manager.cpp
    ${PROJECT_SOURCE_DIR}/src/package_manager/package_manager.cpp
    ${PROJECT_SOURCE_DIR}/src/package_manager_impl/package_manager_impl.cpp

    ${PROJECT_SOURCE_DIR}/src/executors/executor_of_activate.cpp
    ${PROJECT_SOURCE_DIR}/src/executors/executor_of_cleanup.cpp
    ${PROJECT_SOURCE_DIR}/src/executors/executor_of_process_sw_package.cpp
    ${PROJECT_SOURCE_DIR}/src/executors/executor_of_rollback.cpp
    ${PROJECT_SOURCE_DIR}/src/executors/executor_of_verify.cpp

    ${PROJECT_SOURCE_DIR}/src/fsm/fsm_manager.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_activated_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_activating_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_cleaningup_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_idle_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_processing_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_ready_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_rolledback_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_rollingback_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_state.cpp
    ${PROJECT_SOURCE_DIR}/src/fsm/package_manager_verifying_state.cpp

    ${PROJECT_SOURCE_DIR}/src/storage/action_generator.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/install_action.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/remove_action.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/update_action.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/filesystem_swcl_manager.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/ucm_database.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/per_current_status_storage.cpp

    ${PROJECT_SOURCE_DIR}/src/sm/sm_service.cpp

    ${PROJECT_SOURCE_DIR}/src/parsing/software_package_parser_impl.cpp
    ${PROJECT_SOURCE_DIR}/src/parsing/software_cluster_manifest_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/parsing/software_package_manifest_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/parsing/software_package.cpp

  ${NET_BINDING_SRC_FILES}
)

add_executable(${APP_EXECUTABLE}
	${PROJECT_SOURCES}
	${MAIN_src}
)

target_include_directories(${APP_NAME}
	PRIVATE ${PROJECT_SOURCE_DIR}/src/
	PRIVATE ${GEN_DEST}/includes/
	PRIVATE ${GEN_DEST}/net-bindings/vsomeip/
  PRIVATE ${VSOMEIP_INCLUDE_DIRS}
)

target_link_libraries (${APP_EXECUTABLE} ${CMAKE_THREAD_LIBS_INIT} 
        ara::exec_execution_client ara_com e2exf e2e ara_vsomeipbinding ara::log 
        Boost::filesystem ara::core
        ara::ara_ucm_libcrypto
	ara::ara_ucm_libextraction
	ara::ara_ucm_libtransfer
	ara::ara_ucm_libparsing
	Boost::filesystem
	Boost::thread
	Poco::Foundation
        Poco::Zip
        apd::manifestreader
        ara::ara_keyvaluestorage
        ara::ara_kvstype
        ara::ara_updateper
        )

apd_install_app_executable(${APP_NAME} ${APP_EXECUTABLE})

set(COM_CONFIG_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_CM_MANIFEST.json)
apd_install_app_com_manifest(${CMAKE_PROJECT_NAME} ${COM_CONFIG_FILENAME})

set(EM_CONFIG_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_EM_MANIFEST.json)
apd_install_app_execution_manifest(${CMAKE_PROJECT_NAME} ${EM_CONFIG_FILENAME})

set(LT_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_LT_MANIFEST.json)
apd_install_app_log_trace_manifest(${CMAKE_PROJECT_NAME} ${LT_MANIFEST_FILENAME})

set(PER_CONFIG_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_PER_MANIFEST.json)
apd_install_app_persistency_manifest(${CMAKE_PROJECT_NAME} ${PER_CONFIG_FILENAME})

set(SI_MANIFEST_FILENAME ${GEN_DEST}/processes/${PROC_NAME}_SI_MANIFEST.json)
apd_install_app_service_instance_manifest(${CMAKE_PROJECT_NAME} ${SI_MANIFEST_FILENAME})

## UCM specific files
# create empty files for installation
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/kvsdatabase.json)
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/swpackage_transfer_status_database.json)
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/swpackage_current_status_database.json)
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/HISTORY.json)

# install the files
apd_install_app_file(${PROJECT_NAME} var ${CMAKE_CURRENT_BINARY_DIR}/kvsdatabase.json)
apd_install_app_file(${PROJECT_NAME} var ${CMAKE_CURRENT_BINARY_DIR}/swpackage_transfer_status_database.json)
apd_install_app_file(${PROJECT_NAME} var ${CMAKE_CURRENT_BINARY_DIR}/swpackage_current_status_database.json)

# create the swcl working directory
set(UCM_VAR_DIR "${CMAKE_INSTALL_LOCALSTATEDIR}/lib/apd_ucm")

message(STATUS "UCM var directory is ${UCM_VAR_DIR}, change by setting UCM_VAR_DIR")

install(DIRECTORY DESTINATION ${UCM_VAR_DIR}/swcls)

install(DIRECTORY DESTINATION ${UCM_VAR_DIR}/swps)

install(DIRECTORY DESTINATION ${UCM_VAR_DIR}/tmp
    DIRECTORY_PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_WRITE GROUP_EXECUTE
        WORLD_READ WORLD_WRITE WORLD_EXECUTE
)

# install default files into it
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/HISTORY.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${UCM_VAR_DIR})

install(FILES
    ${PROJECT_SOURCE_DIR}/files/etc/PROCESSES.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${UCM_VAR_DIR})
    
install(FILES ${PROJECT_SOURCE_DIR}/files/SWCL_BASE/SWCL_MANIFEST.json PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION
    ${UCM_VAR_DIR}/swcls/SWCL_BASE/1.0.0-0)

