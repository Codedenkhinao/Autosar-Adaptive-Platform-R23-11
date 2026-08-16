
set(APP_NAME vehicle_package_manager)
set(APP_EXECUTABLE ${APP_NAME})
set(PROC_NAME vehicle_package_manager)
set(GEN_DEST ${GEN_DEST}/${PROC_NAME})

file(GLOB_RECURSE NET_BINDING_SRC_FILES "${GEN_DEST}/net-bindings/*.cpp")

set(MAIN_src
    ${PROJECT_SOURCE_DIR}/src/main.cpp)

set(PROJECT_SOURCES
    ${PROJECT_SOURCE_DIR}/src/campaign_steps/activation_step.cpp
    ${PROJECT_SOURCE_DIR}/src/campaign_steps/process_step.cpp
    ${PROJECT_SOURCE_DIR}/src/campaign_steps/rollout_step.cpp
    ${PROJECT_SOURCE_DIR}/src/campaign_steps/swpkg_step.cpp
    ${PROJECT_SOURCE_DIR}/src/campaign_steps/transfer_step.cpp
    ${PROJECT_SOURCE_DIR}/src/campaign_steps/ucm_step.cpp
    ${PROJECT_SOURCE_DIR}/src/package_management_service/data_transfer.cpp
    ${PROJECT_SOURCE_DIR}/src/package_management_service/find_service.cpp
    ${PROJECT_SOURCE_DIR}/src/package_management_service/package_management_app.cpp
    ${PROJECT_SOURCE_DIR}/src/parsing/vehicle_package_parser.cpp
    ${PROJECT_SOURCE_DIR}/src/parsing/vehicle_package.cpp
    ${PROJECT_SOURCE_DIR}/src/parsing/vehicle_package_container.cpp
    ${PROJECT_SOURCE_DIR}/src/storage/ucm_master_database.cpp
    ${PROJECT_SOURCE_DIR}/src/vehicle_driver_application/vehicle_driver_application_interface.cpp
    ${PROJECT_SOURCE_DIR}/src/vehicle_package_manager/subordinates.cpp
    ${PROJECT_SOURCE_DIR}/src/vehicle_package_manager/vehicle_package_manager.cpp
    ${PROJECT_SOURCE_DIR}/src/vehicle_package_manager/vehicle_package_manager_impl.cpp
    ${PROJECT_SOURCE_DIR}/src/calls.cpp
    ${PROJECT_SOURCE_DIR}/src/vehicle_package_manager_app/vehicle_package_management_application.cpp
    ${PROJECT_SOURCE_DIR}/src/vehicle_state_manager_interface/vehicle_state_manager_interface.cpp

  ${NET_BINDING_SRC_FILES}
)

add_executable(${APP_EXECUTABLE}
	${PROJECT_SOURCES}
	${MAIN_src}
)

target_include_directories(${APP_NAME}
	PRIVATE ${PROJECT_SOURCE_DIR}/src/
	PRIVATE ${PROJECT_SOURCE_DIR}/src/campaign_steps
        PRIVATE ${PROJECT_SOURCE_DIR}/src/fsm
        PRIVATE ${PROJECT_SOURCE_DIR}/src/package_management_service
        PRIVATE ${PROJECT_SOURCE_DIR}/src/parsing
        PRIVATE ${PROJECT_SOURCE_DIR}/src/storage
        PRIVATE ${PROJECT_SOURCE_DIR}/src/vehicle_package_manager
        PRIVATE ${PROJECT_SOURCE_DIR}/src/vehicle_package_manager_app
        PRIVATE ${PROJECT_SOURCE_DIR}/src/vehicle_state_manager_interface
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
	Boost::iostreams
	Poco::Foundation
       Poco::Zip
        apd::manifestreader
        ara::ara_keyvaluestorage
        ara::ara_kvstype
        ara::ara_updateper
        )

apd_install_app_executable(${APP_NAME} ${APP_EXECUTABLE})
#apd_install_app_execution_manifest(${APP_NAME} ${EM_CONFIG_FILENAME})
#apd_install_app_file_rename(${PROJECT_NAME} etc ${SI_MANIFEST_FILENAME} service_instance_manifest.json)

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

# # UCM master specific files
# create empty files for installation
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/kvsdatabase.json)
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/vehiclepackage_transfer_status_database.json)
file(TOUCH ${CMAKE_CURRENT_BINARY_DIR}/UCM_MASTER_HISTORY.json)

# install the files
apd_install_app_file(${PROJECT_NAME} var ${CMAKE_CURRENT_BINARY_DIR}/kvsdatabase.json)
apd_install_app_file(${PROJECT_NAME} var ${CMAKE_CURRENT_BINARY_DIR}/vehiclepackage_transfer_status_database.json)

# create the swcl working directory
set(UCM_VAR_DIR "${CMAKE_INSTALL_LOCALSTATEDIR}/lib/apd_ucm")

message(STATUS "UCM var directory is ${UCM_VAR_DIR}, change by setting UCM_VAR_DIR")

# install default files into it
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/UCM_MASTER_HISTORY.json
    PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ DESTINATION ${UCM_VAR_DIR})
