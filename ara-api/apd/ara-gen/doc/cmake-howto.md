## CMake usage with aragen

### CMake functions available for aragen

#### add_middleware_interfaces
The purpose of this function is to add target **MakeTargetName**, generating middleware interfaces, to the list of make targets.

It also adds dependency on **MakeTargetName** to the **all** make target.

By the middleware interfaces the content of **/includes** subfolder is assumed.

Usage:

```
add_middleware_interfaces(
        DESTINATION OutputDirectoryForGeneratedFiles
        TARGET MakeTargetName
        SWC_FQN FullyQualifiedNameOfSoftwareComponent
        ARXMLS ListOfInputArxmls
)
```

#### add_process_artifacts
The purpose of this function is to add target **MakeTargetName**, generating process related artifacts, to the list of make targets.

It also adds dependency on **MakeTargetName** to the **all** make target.

By process related artifacts the content of **/processes** subfolder is assumed.

As network binding is per-process, content of **/net-bindings/*/** subfolders is also process related artifact.

Usage:

```
add_process_artifacts(
        DESTINATION OutputDirectoryForGeneratedFiles
        TARGET MakeTargetName
        PROCESS_FQN FullyQualifiedNameOfProcess
        ARXMLS ListOfInputArxmls
)
```

#### add_machine_artifacts
The purpose of this function is to add target **MakeTargetName**, generating machine related artifacts to the list of make targets.

It also adds dependency on **MakeTargetName** to the **all** make target.

By machine related artifacts the content of **/machines** subfolder is assumed.

Usage:

```
add_machine_artifacts(
        DESTINATION OutputDirectoryForGeneratedFiles
        TARGET MakeTargetName
        MACHINE_FQN FullyQualifiedNameOfMachine
        ARXMLS ListOfInputArxmls
)
```

#### add_swcl_artifacts
The purpose of this function is to add target **MakeTargetName**, generating software cluster related artifacts to the list of make targets.

It also adds dependency on **MakeTargetName** to the **all** make target.

By software cluster related artifacts the content of **/software_clusters** subfolder is assumed.

Usage:

```
add_swcl_artifacts(
        DESTINATION OutputDirectoryForGeneratedFiles
        TARGET MakeTargetName
        SWCL_FQN FullyQualifiedNameOfSoftwareCluster
        ARXMLS ListOfInputArxmls
)
```

#### add_swp_artifacts
The purpose of this function is to add target **MakeTargetName**, generating software cluster related artifacts to the list of make targets.

It also adds dependency on **MakeTargetName** to the **all** make target.

By software package related artifacts the content of **/software_packages** subfolder is assumed.

Usage:

```
add_swp_artifacts(
        DESTINATION OutputDirectoryForGeneratedFiles
        TARGET MakeTargetName
        SWCL_FQN FullyQualifiedNameOfSoftwarePackage
        ARXMLS ListOfInputArxmls
)
```

#### add_types
The purpose of this function is to add target **MakeTargetName**, generating header files of types to the list of make targets.

It also adds dependency on **MakeTargetName** to the **all** make target.

The header files are placed inside the **/include** subfolder.
If FullyQualifiedNameOfType is set to "ALL", all types are generated.

Usage:

```
add_types(
        DESTINATION OutputDirectoryForGeneratedFiles
        TARGET MakeTargetName
        TYPES_FQN FullyQualifiedNameOfType
        ARXMLS ListOfInputArxmls
)
```

#### Example Use cases

How RADAR sample can be processed

```
set(APP_NAME radar)
set(GEN_DEST ${PROJECT_BINARY_DIR}/gen/${APP_NAME})

set(SWC_FQN /apd/da/radarService)
set(PROCESS_NAME radarService_instance1)
set(PROCESS_FQN /apd/da/${PROCESS_NAME})
set(APP_EXECUTABLE ${APP_NAME})
set(MACHINE /apd/da/${APP_NAME}Machine)
set(TYPES /apd/MyType,/apd/MyOtherType)
set(VSOMEIP_CONFIG_FILENAME ${GEN_DEST}/machines/vsomeip/${APP_NAME}machine_vsomeip.json)
set(EM_CONFIG_FILENAME ${GEN_DEST}/processes/${PROCESS_NAME}_MANIFEST.json)

set(INTERFACES_MAKE_TARGET ${APP_NAME}InterfacesGenerated)
set(PROCESS_ARTIFACTS_MAKE_TARGET ${APP_NAME}ProcessGenerated)
set(MACHINE_ARTIFACTS_MAKE_TARGET ${APP_NAME}MachineGenerated)
set(TYPES_MAKE_TARGET ${APP_NAME}TypesGenerated)

set(ARA_INCLUDE_DIRS "${GEN_DEST}/includes" "${CMAKE_SOURCE_DIR}/ara-api/com/inc")

add_middleware_interfaces(
        DESTINATION ${GEN_DEST}
        TARGET ${INTERFACES_MAKE_TARGET}
        SWC_FQN ${SWC_FQN}
        ARXMLS ${ARXMLS}
)

add_process_artifacts(
        DESTINATION ${GEN_DEST}
        TARGET ${PROCESS_ARTIFACTS_MAKE_TARGET}
        PROCESS_FQN ${PROCESS_FQN}
        ARXMLS ${ARXMLS}
)

add_machine_artifacts(
        DESTINATION ${GEN_DEST}
        TARGET ${MACHINE_ARTIFACTS_MAKE_TARGET}
        MACHINE_FQN ${MACHINE}
        ARXMLS ${ARXMLS}
)

add_types(
        DESTINATION ${GEN_DEST}
        TARGET ${TYPES_MAKE_TARGET}
        TYPES_FQN ${TYPES}
        ARXMLS ${ARXMLS}
)

set(ADAPTIVEAUTOSARAPPLICATION_src
        ../radar/src/main_${APP_NAME}.cpp
        ../radar/src/${APP_NAME}_activity.cpp
        ../radar/inc/${APP_NAME}_activity.h
        ${${INTERFACES_MAKE_TARGET}_SOURCES}
        ${${PROCESS_ARTIFACTS_MAKE_TARGET}_SOURCES}
)


include_directories(
        ${VSOMEIP_INCLUDE_DIRS}
        ${ARA_INCLUDE_DIRS}
        ../radar/inc
)

add_executable(${APP_EXECUTABLE} ${ADAPTIVEAUTOSARAPPLICATION_src})
target_link_libraries(${APP_EXECUTABLE} ${ARA_LIBRARIES} ara::exec_execution_client Threads::Threads)

add_dependencies(${APP_EXECUTABLE} ${INTERFACES_MAKE_TARGET} ${PROCESS_ARTIFACTS_MAKE_TARGET} ${MACHINE_ARTIFACTS_MAKE_TARGET} ${TYPES_MAKE_TARGET})

install(TARGETS ${APP_EXECUTABLE} RUNTIME DESTINATION bin)

# Add vsomeip configuration file
install(FILES ${VSOMEIP_CONFIG_FILENAME} PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc RENAME vsomeip.json)

# EM manifest
install(FILES ${EM_CONFIG_FILENAME} PERMISSIONS OWNER_READ GROUP_READ WORLD_READ DESTINATION etc RENAME MANIFEST.json)


```
