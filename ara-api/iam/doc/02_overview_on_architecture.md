Overview on architecture {#overview_on_architecture}
====================================================

[TOC]

# Design approach / Design principles {#design_approach_iam}

## Overview {#design_approach_overview_iam}
\image html iam_architecture.png "Architectural overview of the access management"
\image latex iam_architecture.pdf "Architectural overview of the access management" width=15cm
The identity and access management (IAM) is performed in two separate places.

A system application, the Access Manager (AM), centrally gathers the information which actions by which adaptive applications are allowed. This pair of an adaptive application (or rather a reference to that application) and an allowed action is called grant. The Access Manager provides an ipc interface to allow queries if grants are allowed. The Access Manager thus represents a central Policy Decision Point (PDP).

Policy Enforcement Points (PEPs) are usually placed within the functional clusters and services that offer functionality.
Using the GrantQueryClient API of the execution manager (see header file /ara/exec/find_process.h), the code implementing a PEP can perform an identification of the caller and trigger a query to the Access Manager to determine whether a given action should be permitted.

## Testability {#design_approach_testability_iam}
To allow for an implementation of unit tests with as little side effects and dependencies as possible, many classes are split into separate interface and implementation (Impl) classes, and foreign classes that do not follow this separation are wrapped into custom adapter classes. Some parts which rely on specific file / folder structures to parse data are also checked. In such a case the needed file structure is created in a temporary folder during the run of the test.

Nearly all the code is checked by unit tests.

To simplify the internals of the IAM implementation the unit tests as well as helper classes for the unit test are not shown in the class diagrams of this chapter.

# Class Overview {#class_overview_iam}

## IPC {#class_overview_ipc}
The IAM implementation provides its own library for ipc communication.

\image html ipc_class_overview.png "Class diagram: IPC"
\image latex ipc_class_overview.pdf "Class diagram: IPC" width=10cm

For a client ipc socket the class [IPCClientAdapterImpl](@ref ara::iam::ifc::ipc::IPCClientAdapterImpl) is used. This class inherits from an abstract base class [IPCClientAdapterInterface](@ref ara::iam::ifc::ipc::IPCClientAdapterInterface).

For a server ipc socket the class [IPCServerAdapterImpl](@ref ara::iam::ifc::ipc::IPCServerAdapterImpl) is used. This class inherits from an abstract base class [IPCServerAdapterInterface](@ref ara::iam::ifc::ipc::IPCServerAdapterInterface). The implementation also provides the functionality to obtain the process id of the client (by using [GetPeerPID](\ref ::ara::iam::ifc::ipc::IPCServerAdapterImpl::GetPeerPID) or by using [ReceiveClientPID](\ref ::ara::iam::ifc::ipc::IPCClientAdapterImpl::SendCredentials) and [ReceiveClientPID](\ref ::ara::iam::ifc::ipc::IPCServerAdapterImpl::GetPeerPID) process.

The uses of abstract base classes for the client as well as the server allows mocking of the implementation of the ipc channel to allow further unit testing.

## Grant {#class_overview_grant}
\image html grant_class_overview.png "Class diagram: Grant"
\image latex grant_class_overview.pdf "Class diagram: Grant" width=10cm
Grants are used to specify actions. They must be implemented as a child class of the abstract base class [Grant](@ref ara::iam::ifc::grant::Grant).

The base class [Grant](@ref ara::iam::ifc::grant::Grant) does not contain any members to specify the action or identify the remote. Thus, any real grant must inherit from this class. If a grant is used to allow access to a specific resource, then the resource or a reference/identifier to it must be added as member of the child class. If the grant is given to a specific application, a reference to this application must be added as well.

To check if a grant is allowed, an instance of the specialized grant class is created, and the values of members variable are set. It is then checked that an identical instance of this grant is contained in the list of the allowed grants. The list of allowed grants is, as later explained, is a combination of several json files.

Each different child classes of [Grant](@ref ara::iam::ifc::grant::Grant) shall be using a different identifier value of the enum [EGrantType](@ref ara::iam::grant::EGrantType). If two grants are using the same value of EGrantType the two grants shall be instances of the same class. Once a class has been given a specific EGrantType value the class should be marked as final to ensure that this class cannot be the base class of subsequent grants.

Furthermore, each child class must have a public static const data member kTypeStr which specifies the type string which is used as part of the json serialization of the current child class. This string must be unique for each specialization of a grant.

Class inheriting from the base class [Grant](@ref ara::iam::ifc::grant::Grant) shall implemented all abstract functions. These functions are needed to compare and sort instances of grants and provide serialization.

The serialization is not only needed to parse the grants given in the json format, but also to transfer the grants over an ipc channel. To allow a static allocation of the memory used to transfer grants the binary serialization of a grant may use up to [kMaxSizeBytesGrantIPC](@ref ara::iam::ifc::grant::kMaxSizeBytesGrantIPC) bytes. If the binary serialization requires more bytes the value of kMaxSizeBytesGrantIPC must be increased.

Code parts, which will require some changes if a new grant is added, are using static_asserts based on the enum [EGrantType](@ref ara::iam::grant::EGrantType) to ensure that these can be found very easily.

To simplify the handling of grants of locally running application the abstract class [GrantProcess](@ref ara::iam::ifc::grant::GrantProcess) is introduced. This class manages the data needed to identify a local adaptive application. The resource to which the access is granted shall be specified in child class. This also simplifies the creation and maintenance of the list of allowed grants. For grants inheriting from this class, the process information is automatically set during loading based on the application manifest.

A possible implementation of a grant is the class [GrantDemoFC](@ref ara::iam::ifc::grant::GrantDemoFC), which is used for testing purposes.

## GrantQueryClient {#class_overview_gqc}
The client library can be used to check if a grant is allowed. Grants are specified by child classes of the base class base [Grant](@ref ara::iam::ifc::grant::Grant). The grant [GrantDemoFC](@ref ara::iam::ifc::grant::GrantDemoFC) is used for testing purposes.

\image html grant_query_client_class_overview.png "Class diagram: GrantQueryClient"
\image latex grant_query_client_class_overview.pdf "Class diagram: GrantQueryClient" width=10cm

The client library consists of a single function ara::iam::ifc::grantqueryclient::HasGrant<T> where the template parameter T is the name of the class of the grant instance. The return value of the function is a ara::core::Future<bool>. If an error occurs and the request cannot be processed an appropriate error code is returned.

This function creates a separate thread which an instance of the [IAMGrantQueryClientImpl](@ref ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl) to communicate with the Access Manager via an ipc connection. For the ipc connection the class [IPCClientAdapterImpl](@ref ara::iam::ifc::ipc::IPCClientAdapterImpl) is used.

## AccessManager {#class_overview_am}
The IAM implementation is using a whitelist-based approach. Grants stored in manifest files used by the [AccessManager](@ref ara::iam::internal::AccessManager) specify allowed actions. Every action which is not specified is not allowed. The [AccessManager](@ref ara::iam::internal::AccessManager) acts as a central instance to process all incoming requests.

The [AccessManager](@ref ara::iam::internal::AccessManager) is realized as a central class with an event loop triggered by the method [RunEventLoop](@ref ::ara::iam::internal::AccessManager::RunEventLoop), periodically calling [ProcessGrantQueryRequests](@ref ::ara::iam::internal::AccessManager::ProcessGrantQueryRequests) to read and process the grant requests coming in via an ipc channel. The ProcessGrantQueryRequests function checks if a new Request has been made and creates a separate Thread to process this request. For the ipc connection the class [IPCServerAdapterImpl](@ref ara::iam::ifc::ipc::IPCServerAdapterImpl) is used.

Each request consists of a serialized child class inheriting from [Grant](@ref ara::iam::ifc::grant::Grant). To check if a grant has been given, the [AccessManager](@ref ara::iam::internal::AccessManager) performs a check if it can find an identical instance among the list of allowed grants. If the received grant is not contained in the list of allowed grants the grant is forbidden.

Since the [AccessManager](@ref ara::iam::internal::AccessManager) spans the processing of in separate threads it is necessary to allow different threads to access its internal data. These members are stored in the struct [AccessManagerData](@ref ara::iam::internal::AccessManagerData) which is shared among the threads.

\image html access_manager_class_diagram.png "Class diagram: AccessManager"
\image latex access_manager_class_diagram.pdf "Class diagram: AccessManager" width=15cm

The grants are stored in json files and are parse by the class [JSONParser](@ref ara::iam::internal::JSONParser)). The details of the needed files can be found in the [technical details](@ref technical_details_iam_storage) section. All allowed grants are stored in the class [GrantStorage](@ref ara::iam::internal::GrantStorage). This uses a std::map to efficiently access the stored grants. For the comparison, the helper struct [KeyWrapperLess](@ref ara::iam::internal::GrantStorage::KeyWrapperLess) is used.

To check if a binary serialization of a grant does exist in an instance of GrantStorage the helper class [GrantCheckHelper](@ref ara::iam::internal::GrantCheckHelper) is used.

Finally, the [AccessManager](@ref ara::iam::internal::AccessManager) needs an instance of the [ExecutionClient](@ref ara::exec::ExecutionClient) to indicated that all preprocessing (e.g. initial loading of all allowed grants) has been performed and it is now ready to process requests.

# Dynamic Behavior {#dynamic_beh_iam}

## GrantQueryClient - API usage {#gqc_api_usage}
\image html grant_query_client_api_usage.png "Sequence diagram: GrantQueryClient API usage"
\image latex grant_query_client_api_usage.pdf "Sequence diagram: GrantQueryClient API usage" width=15cm

To determine whether a user has access to a certain resource, a corresponding grant has to be created and need to be passed to the HasGrant() method. If the adaptive application which is the initial trigger of the grant check needs to be identified, it is up to the caller or of the HasGrant() implement the necessary code. One possible way of doing such an identification is to obtain the pid of the calling process using SO_PEERCRED (see [GetPeerPID](\ref ::ara::iam::ifc::ipc::IPCServerAdapterImpl::GetPeerPID ) for a possible implementation) and use FindProcess() method of the execution manager. The caller shall ensure that the original calling process is still running and the pid has not been reassigned. Such a race condition may happen during the time the internal functionality to map a pid to an adaptive application is called.

The [HasGrant()](\ref ::ara::iam::ifc::grantqueryclient::HasGrant<T>()) is used to check if a grant is allowed. The HasGrant method is a wrapper to trigger the actual processing in a separate thread. In the worker thread an instance of [IAMGrantQueryClientImpl](@ref ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl) will be created which will do the actual processing. In the diagram shown above only the part HasGrant call of [IAMGrantQueryClientImpl](@ref ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl) is shown.

The [IAMGrantQueryClientImpl](@ref ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl) will itself create an instance of [IPCClientAdapterImpl](@ref ara::iam::ifc::ipc::IPCClientAdapterImpl) to open an ipc connection to the [AccessManager](@ref ara::iam::internal::AccessManager). The parameters for the ipc connection are specified in the ipc_parameters.h file. Each call of the HasGrant() method will trigger the creation of a new ipc connection. Connections will not be reused.

The grant to check needs to be serialized and transmitted over the ipc connection. The [IAMGrantQueryClientImpl](@ref ara::iam::ifc::grantqueryclient::IAMGrantQueryClientImpl) itself will wait for a return transmission from the [AccessManager](@ref ara::iam::internal::AccessManager) if the grant is allowed, not allowed or an error occurred during the processing of the request occurred.

If an error or timeout with the ipc connection occurs or there is any other problem regarding the query an appropriate error [GrantQueryClientErrc](@ref ara::iam::ifc::grantqueryclient::GrantQueryClientErrc) is returned. 

Furthermore, it is advised to disable the signal handling of SIG_PIPE. The GrantQueryClient is using pipes and if the communication with the access manager is not possible a SIG_PIPE may be triggered. If the signal handling of SIG_PIPE has not been changed, this may lead to a termination of the process using the GrantQueryClient.

## AccessManager - Startup {#am_startup}
The initialization of the [AccessManager](@ref ara::iam::internal::AccessManager) requires that an ipc server socket needs to be opened and all allowed grants are loaded.

For the ipc socket initialization some parameters are needed. To simplify testing an already initialized instance of a class implementing the [IPCServerAdapterInterface](@ref ara::iam::ifc::ipc::IPCServerAdapterInterface) interface needs to be passed. This is usually an instance of [IPCServerAdapterImpl](@ref ara::iam::ifc::ipc::IPCServerAdapterImpl), which provides socket ipc functionality to the [AccessManager](@ref ara::iam::internal::AccessManager). The initialization may be performed by AccessManager::InitServerAdapter which passes the default parameters which are used by the AccessManager and the client library. The parameters for the ipc connection are specified in the ipc_parameters.h file.

The [AccessManager](@ref ara::iam::internal::AccessManager) also is initialized with an instance of the [GrantStorage](@ref ara::iam::internal::GrantStorage) class, which stores the grant information. The given instance of the GrantStorage need to be initialized using the [InitGrantStorage](@ref ::ara::iam::internal::AccessManager::InitGrantStorage) functionality. This call triggers a search of all folders which may contain usable grant configuration files. These files are parsed, and the loaded grants are added to the list of allowed grants. If the base class of a loaded grant is [GrantProcess](@ref ara::iam::ifc::grant::GrantProcess) the process information needs to be updated, before adding it to the list of allowed grants. The process information is obtained by the call of [GetProcessFromManifest](@ref ::ara::iam::internal::GrantStorage::GetProcessFromManifest) functionality. If no process information could be obtained (e.g. entry process_name is missing in application manifest), the grant is dropped. For testing purposes, it also possible to manually add grants in the [GrantStorage](@ref ara::iam::internal::GrantStorage) instance before passing it to the AccessManager.

Grants grants shall be placed the configuration files <APD_APP_INSTALL_PREFIX>/<APP_NAME>/etc/access_control_lists.json. In the demonstrator <APD_APP_INSTALL_PREFIX> is, unless configured otherwise, the /opt folder. During the loading of the grants for each subfolder of <APD_APP_INSTALL_PREFIX> it is checked, if a file matching the previously mentioned pattern exists. To perform the necessary filesystem checks the [Filesystem](@ref ::ara::iam::internal::os::Filesystem) utilities are being used. If this is not the case this subfolder is skipped. A list list of the processed files is being written to the log output.

The manifest files are being processed by the [JSONParser](@ref ara::iam::internal::JSONParser). Parsing of the file also includes a checking if the corresponding json schema returned by [GetJsonSchema](\ref ::ara::iam::ifc::grant::GetJsonSchema()). Grants are parsed and added to the storage container [GrantStorage](@ref ara::iam::internal::GrantStorage).

After the initialization phase is completed the access manger is notifying the execution manager that it is running and waits for incoming connections.

## AccessManager - Handling of requests {#am_request_handling}
\image html access_manager_handling_of_requests.png "Sequence diagram: AccessManager request handling"
\image latex access_manager_handling_of_requests.pdf "Sequence diagram: AccessManager request handling" width=15cm
After starting [RunEventLoop](@ref ::ara::iam::internal::AccessManager::RunEventLoop), the [ProcessGrantQueryRequests](@ref ara::iam::internal::AccessManager::ProcessGrantQueryRequests) method is called and enters a loop that ends only when termination is requested via SIGKILL or via the static [EndEventLoop](@ref ::ara::iam::internal::AccessManager::EndEventLoop) method.

The loop uses the [EstablishNewClientConnection](@ref ::ara::iam::ifc::ipc::IPCServerAdapterImpl::EstablishNewClientConnection) method of the [IPCServerAdapterImpl](@ref ara::iam::ifc::ipc::IPCServerAdapterImpl) to listen for new connection requests on the socket. Even without a new connection this method will return after a predefined timeout, allowing for a periodic polling of the termination condition.

If a new ipc connection has been established, a new thread is spawned for it and the new request is processed within the [HandleNewClientConnection](@ref ara::iam::internal::AccessManager::HandleNewClientConnection) method. The helper class [GrantCheckHelper](@ref ara::iam::internal::GrantCheckHelper) is used for the further processing. Before checking if the received grant is allowed the binary serialization of the received grant needs to be parsed. The list of allowed grants is kept in an instance of [GrantStorage](@ref ara::iam::internal::GrantStorage).

The result is sent back using the same ipc connection. If an error occurs during the checking of an appropriate error is returned.

# Technical details {#technical_details_iam}

## Storage of grant information {#technical_details_iam_storage}
Currently there is only one the grant [GrantDemoFc](@ref ara::iam::ifc::grant::GrantDemoFC) available. Thefore the possible file structure of the allowed grants is rather limited.

Grants are stored in json manifest files. These files are located in application specific folders under the to folder <APD_APP_INSTALL_PREFIX>. For an adaptive application named app1 the expected path for the json file containing grants would be <APD_APP_INSTALL_PREFIX>/app1/etc/access_control_list.json.

If grants inheriting from the class [GrantProcess](@ref ara::iam::ifc::grant::GrantProcess) are used, the application manifest <APD_APP_INSTALL_PREFIX>/<APP_NAME>/etc/MANIFEST.json shall also exists and contain an non empty string entry for the process_name. The lookup API of the execution manager is using the same string to identify a process. If this is not the case, all grants inheriting from the class [GrantProcess](@ref ara::iam::ifc::grant::GrantProcess) will be dropped, since an identification of this application is not possible. A warning message informing of these dropped grants is logged.

The grants follow a whitelist approach. If no grants have been loaded, a warning message is logged, that IAM will always return that any requested action will be forbidden.

### Example {#gqc_example}
For each adaptive application a file specifying grants may be used. The location of the file is <APD_APP_INSTALL_PREFIX>/<APP_NAME>/etc/access_control_lists.json. The value of <APD_APP_INSTALL_PREFIX> is typically set to /opt in the demonstrator.

The following excerpt from a manifest file is showing the allowed grants:
```Json
(
    {
    "grants": [
        {
            "type": "GrantDemoFC",
            "DemoFile": "DemoFile1"
        },
        {
            "type": "GrantDemoFC",
            "DemoFile": "DemoFile2"
        }
    ]}
)
```

The attributes needed to be specified may depend an the chosen type of grant. Futhermore the attributes needed to identify the process may also be dependant on the selected grant.

Since the access_control_lists.json files are typically application specific and the installation of these files is most likely parts of the installation routine of the adaptive application itself, the creation and distribution is outside the scope of this document.

# Usage of the GrantQueryClient API {#api_usage}
## Build system setup and installation {#gqc_build_and_install}
To use the grant query client you need to add ara-iam as an additional dependency to your yocto receipt:
```
DEPENDS += " \
    ara-iam \
"
```

In your CMake project you need to add the dependency to ara-iam to your target (e.g. ${PROJECT_NAME}):
```
find_package(ara-iam REQUIRED)
# [...]
target_link_libraries (${PROJECT_NAME} ara::iam)
```

## Code {#gqc_code}
The code to check if a grant is allowed consists of one single call to the grantqueryclient api and checking the return value.

Please note that the grant may require additional information to identify the adaptive application, which is requesting access. The identification of the adaptive application needs to be performed by the caller of the grant query client. It is vendor specific since different implementations are possible. For the demonstrator the find process api (see ara/exec/find_process.h) may be used to map a process id (pid) to the ProcessSpecifier. Obtaining the remote pid may require the using of Unix domain sockets.

In this example the identification of the calling application is not shown and it is assumed that the ProcessSpecifier "testApp" is already known.

```cpp
#include <iostream>
#include <csignal>

// Include for the grant query client itself
#include "ara/iam/ifc/grantqueryclient/grant_query_client.h"

// For the example the GrantDemoFC is checked. If another grant
// is checked its appropriate header files needs to be included
#include "ara/iam/ifc/grant/grant_demo_fc.h"

int main()
{
    // Setup the signal handler for SIGPIPE.
    // If SIGPIPE is not disabled and for some reason a SIGPIPE is raised (e.g. a broken ipc connection),
    // the application would terminate instead of returning that an error occurred during the check. Such
    // an error can occur in the ipc connection to the access_manager as well a an ipc connection to a
    // functional cluster which is also using an ipc connection.
    if (SIG_ERR == std::signal(SIGPIPE, SIG_IGN)) 
    {
        std::cout << "Warning: Unable to set the action for SIGPIPE to ignore" << std::endl;
        return 1;
    }

    // Create the grant you want to check
    ara::iam::ifc::grant::GrantDemoFC grant(ara::exec::ProcessSpecifier("testApp"), ara::core::InstanceSpecifier("test"));

    // Check via the PDP if the grant is allowed
    const ara::core::Future<bool> resFuture = ara::iam::ifc::grantqueryclient::HasGrant(grant);

    // Wait for the Future to obtain the result
    const ara::core::Result<bool> res = resFuture.GetResult();

    // Check the result
    if (res.HasValue())
    {
        if (res.Value())
        {
            std::cout << "grant is allowed" << std::endl;
        }
        else
        {
            std::cout << "grant is forbidden" << std::endl;
        }
    }
    else
    {
        std::cout << "some kind of error occurred" << std::endl;
    }

    return 0;
}
```

# Used OSS components {#used_oss_components}
This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS                            | Version                                  | Explanation                     | Binding                                                | License                      | License Version      |
|:-------------------------------|:----------------------------------------:|:-------------------------------:|:------------------------------------------------------:|:----------------------------:|:--------------------:|
| GTest/GMock                    | 1.8.1                                    | SDE (Unit Testing)              | static library                                         | BSD-3-Clause                 | NA                   |
| RapidJSON                      | 1.1.0                                    | JSON Functionality              | header only, static linked                             | MIT                          | NA                   |
| BOOST                          | 1.71.0                                   | Usage of variant and filesystem | static (header file inclusion)                         | Boost Software License       | BSL-1.0              |
| POCO C++ Libraries             | 1.9.0                                    | Usage of serialization          | dynamic library                                        | Boost Software License       | BSL-1.0              |
