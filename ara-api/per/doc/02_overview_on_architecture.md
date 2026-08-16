Overview on architecture {#overview_on_architecture}
====================================================

# Design approach / Design principles {#design_approach}

The Persistency Functional Cluster offers two mechanisms to access non-volatile memory on an Adaptive machine: File Storage and Key-Value Storage.

Persistency Functional Cluster is implemented as a library which enables it to be run in the context of an application.
This eliminates the need to explicitly manage rights and roles that were configured for the application.
Also, there is no concurrent resource access by several processes as resources are owned exclusively by one process.
Shared access to persistent data can be implemented by an application providing ara::com interfaces to exchange the data.

In order to start and shut down all functional clusters which implements direct ARA interfaces, the application should use ara::core::Initialize and ara::core::Deinitialize. To ensure a correct initialization/de-initialization procedure, Persistency Functional Cluster implements its own pair of ara::per::ifc::Initialize and ara::per::ifc::Deinitialize, which will be triggered by ara::core::Initialize and ara::core::Deinitialize.

Persistency Functional Cluster is able to take care of the integrity of the stored data. The Persistency Functional Cluster can use redundant information to detect data corruption. In this respect, there are two types of measures supported by Persistency Functional Cluster: CRC and "M out of N" schema. Those are configurable during deployment and can be used independantly or together.

Persistency Functional Cluster is able to generate statistics regarding the amount of used resources by calling: GetCurrentKeyValueStorageSize, GetCurrentFileStorageSize or GetCurrentFileSize.

Persistency Functional Cluster is prepared to handle concurrent access from multiple threads of the same application, running in the context of the same Process. To create shared access to a Key-Value Storage or File Storage, either the SharedHandle returned by OpenKeyValueStorage and OpenFileStorage can be passed on (i.e. copied) to another thread, or OpenKeyValueStorage and OpenFileStorage can be called in independent threads for the same Key-Value Storage or File Storage, respectively.


## Key-Value Storage {#key_value_storage}

Key-Value Storage is implemented by providing a class KeyValueStorage.
Every instance of this class represents one Key-Value database, so an Application can use multiple instances of this class
depending on the number of databases used.

Creating an instance of this class with OpenKeyValueStorage will load all Key-Value elements of the database into RAM.

Afterwards these elements can be accessed by using the APIs GetValue and SetValue.

The synchronization to the physical storage medium will be triggered by calling the method SyncToStorage.

In order to remove all pending changes since the last call of SyncToStorage or since the KeyValueStorage was opened using OpenKeyValueStorage, the method DiscardPendingChanges should be called.

Persistency Functional Cluster is able to store any CppImplementationDataTypes which are properly described in ARXMLs configuration files. 
In order to access these elements the GetValue should be called as in the following snippet:

auto db = ara::per::OpenKeyValueStorage(kvsInstanceSpecifier).ValueOrThrow();
auto value = db->GetValue<cppImplementationDatatype>(keyName).ValueOrThrow();
db->SetValue(keyName, newValue).ValueOrThrow();


## File Storage {#file_storage}

File access is implemented by providing the classes ReadAccessor and ReadWriteAccessor.

The File Storage is accessed using the function OpenFileStorage.

The single files inside of a File Storage are accessed using the methods OpenFileReadOnly, OpenFileWriteOnly and
OpenFileReadWrite provided by the class FileStorage.


# Dependencies on other Functional Clusters {#dependencies_on_other_functional_clusters}

Persistency Functional Cluster uses ara::core types, and is initialized by ara::core::Initialize() and de-initialized by ara::core::Deinitialize().
For debugging purposes the ara::log library is utilized.


# Used OSS components {#used_oss_components}

This sections lists all OSS components used in the implementation of the Functional Cluster, their architectural context and the rationale for their use.

| OSS                            | Explanation                                 | Binding                                                | License                      |
| :----------------------------- | :------------------------------------------ | :----------------------------------------------------- | :--------------------------- |
|  RapidJSON                     |  Database format for the key-value storage- |  header only, statically linked                        |  MIT                         |
|  Google Test                   |  Unit testing                               |  Not relevant                                          |  3-Clause BSD                |
|  Boost.FileSystem              |  File system access                         |  header only, statically linked                        |  Boost Software License      |


# Class Overview {#class_overview}

## KeyValueStorage {#class_key_value_storage}

The class KeyValueStorage offers all methods to access a Key-Value storage and its elements and is created using
OpenKeyValueStorage and passed to the application within a SharedHandle.

Binary data according to SWS_PER_00303 is supported in the form of byte vectors or strings.

## KvsType {#kvs_type}

KvsType is only used internally to keep key-value pairs in RAM.

The class KvsType is a "smart union", which provides support for storing the basic types (POD), extented with std::string, arrays
of nested objects and binary-format support, which stores mem-copyable content.

The class provides a collection of constructors for saving the requested type, with internal meta-data, such as the stored type
checksum, and of course the relevant key.
The stored values can be cast back using the provided GetXXX-APIs.

Additionally, the API provides methods for checking the validity of the data.

The actual implementation is hidden by using the pImpl-pattern.

Usage examples can be found from keyvaluestorage test cases.


## FileStorage {#class_file_storage}

The class FileStorage offers methods to access a File Storage and its files and is created using OpenFileStorage and passed to the application within a SharedHandle.

It uses the two classes ReadAccessor and ReadWriteAccessor to provide access to its files.

The Persistency Functional Cluster offers the user different classes for accessing data while fulfilling the PSE51-requirements, which most of all, denies creation and deletion of new files. This is guaranteed by definition of a PortPrototype typed by a PersistencyFileProxyInterface which is a hint to a Platform integrator that there needs to be a chunk of memory (e.g. folder, address space or one big file) reserved in which the application implementation can create multiple files/accessors and interact with them using methods like getline, write or the stream operators.


## ReadAccessor {#read_accessor}

The class ReadAccessor offers methods to read the content of a file and is created using OpenFileReadOnly or OpenFileReadWrite and passed to the application within a UniqueHandle.


## ReadWriteAccessor {#read_write_accessor}

The class ReadWriteAccessor offers methods to read/write the content of a file and is created using  OpenFileReadWrite or
OpenFileWriteOnly and passed to the application within a UniqueHandle.

It inherits from ReadAccessor.


## ManagedFile {#managed_file}

The class ManagedFile is a low level base of both KeyValueStorage and FileStorage. It is an entity which knows it's bare file paths and redundancy/protection options, while top level entities use ManagedFile's as single "files" via InstanceSpecifiers. Also it is able to create proper filestream decorators according to instance specifier properties.


## SharedHandle {#shared_handle}

The class SharedHandle is used to provide shared access to a Key-Value Storage or a File Storage.


## UniqueHandle {#unique_handle}

The class UniqueHandle is used to provide non-shared access to a file.
