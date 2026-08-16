## TOC
1. Folder structure
2. Implemented features

## 1. Folder structure

The folder structure is that of a multipart FC:

iam
├── doc
│   └── images
├── files
│   ├── cmake
│   ├── manifests
│   └── pkconfig
├── include
│   ├── private
│   │   └── ara
│   │       └── iam
│   │           └── internal
│   │               └── ipc
│   └── protected
│       └── ara
│           └── iam
│               └── ifc
│                   ├── grant
│                   ├── grantqueryclient
│                   ├── ipc
│                   └── parameters
└── src
    ├── access_manager
	│   └── test
    │       └── mock
    ├── libgrant
	│   └── test
	├── libgrantqueryclient
	│   └── test
    │       └── mock
    ├── libipc
	│   └── test
    └── libparameters

The folders of this FC have the following contents:

*  Folder `doc` contains documentation fragments that are part of the generated FCDDesign document.
*  Folder `files/cmake` contains auxiliary files for sharing the CMake project between other APD sub-projects
*  Folder `files/manifests` contains a manifest file for being installed to the target by the Access Manager cmake.
*  Folder `files/pkconfig` contains auxiliary files for sharing the CMake project between other APD sub-projects
*  Folder `include` contains private and protected header files
*  Folder `src/access_manager` contains the sources to build the access manager binary
*  Folder `src/libgrant` contains the sources to build the grant library
*  Folder `src/libgrantqueryclient` contains the sources to build the grantqueryclient library. This library is offering the functionality to query the access manager from other functional clusters.
*  Folder `src/libipc` contains the sources to build the ipc library. This library is used by the access manager and the grantqueryclient to communicate.
*  Folder `src/libparameters` contains parameters which are used by the access manager as well as the grantqueryclient.

## 2. Implemented features

### 2.1 Access Manager
*  The AM parses the grants from the file `/etc/system/iam/access_control_lists.json`
*  Via IPC the AM offers a grant query interface that can be queried using the HasGrant fuction provided in the grant_query_client.h header file.

### 2.2 Grants
*   The avaliable grants are child classes of the grant base class Grant.
*   Subclasses of Grant are identified by the enum EGrantType and must implement the pure virtual methods of the base class.
*   Any grant may contain an arbitrary number of additional parameters, however the serialization of the grants must require less than kMaxSizeBytesGrantIPC bytes for the transmission of the grant via ipc.

### 2.3 GrantQueryClient
*  The grant query client sends a request to the access manager to check if specific grant is avaliable.
*  The identification of original adaptive application wich triggered the checking of the grant has to be performed by the caller of the grant query client.

### 2.4 IPC
*  The ipc library is used for the communication between the grant query client and the access manager.

## 3. Known limitations
The list of known limitations can be found in the document "Specification of Identity and Access Management".
