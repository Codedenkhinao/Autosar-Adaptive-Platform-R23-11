## TOC
1. [Folder structure](#folderstructure)
2. [Implemented features](#implfeatures)
3. [Known limitations](#limitations)

## <a name="folderstructure"></a>1. Folder structure

The folder structure is the following:

```
per
├── doc
├── files
│   ├── cmake
│   └── config
│       └── json-schema
├── include
│   ├── internal
│   │   └── ara
│   │       └── per
│   │           ├── kvstype
│   │           └── manifestaccess
│   ├── private
│   │   ├── ara
│   │   │   └── per
│   │   │       ├── fileaccess
│   │   │       └── test_helpers
│   │   ├── kvsparser
│   │   ├── kvstype
│   │   ├── test
│   │   │   └── file
│   │   └── utility
│   └── public
│       └── ara
│           └── per
│               └── ifc
└── src
    ├── checksum-updater
    ├── fileaccess
    │   └── test
    ├── initialization
    ├── key-value-storage
    │   └── test
    ├── kvsparser
    │   └── test
    ├── kvstype
    │   └── test
    ├── manifestaccess
    │   └── test
    ├── test-helpers
    │   └── file
    ├── update-per
    │   └── test
    └── utility

```

*  Folder `doc` contains documentation fragments that are part of the generated AUTOSAR_EXP_FCDesignPersistency document.
*  Folder `files` contains supplementary files like schema data.
*  Folder `include` contains the API definition for the Functional Cluster Persistency.
*  Folder `src/checksum-updater` contains a helper for updating all checksums of a KVS json file.
*  Folder `src/fileaccess` contains source files for the File Storage implementation.
*  Folder `src/initialization` contains source files for the initialization of Functional Cluster Persistency.
*  Folder `src/key-value-storage` contains source files for the Key-Value Storage implementation.
*  Folder `src/kvsparser` contains source files for the kvsparser implementation.
*  Folder `src/kvstype` contains source files for the kvstype implementation.
*  Folder `src/manifestaccess` contains source files for the manifestaccess implementation.
*  Folder `src/test-helpers` contains unit test helpers.
*  Folder `src/update-per` contains source files for Update/Reset API's which is common code for File Storage and Key-Value Storage implementation.
*  Folder `src/utility` contains the logger instantiation.


## <a name="implfeatures"></a>2. Implemented features

The list of implemented features can be found in the "Demonstrator Design of Functional Cluster Persistency" document (AUTOSAR_EXP_FCDesignPersistency), especially in chapter "2.1 Design approach/Design principles".


## <a name="limitations"></a>3. Known limitations

The list of known limitations can be found in chapter "1.1 Known limitations" from the "Demonstrator Design of Functional Cluster Persistency" document (AUTOSAR_EXP_FCDesignPersistency).

