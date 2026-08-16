# UCM Readme

## TOC

1. Folder structure
2. Implemented features
3. Known limitations

## 1. Folder structure

The folder structure is:

    pkgmgr
    ├── arxmls
    ├── doc
    │   └── images
    ├── files
    │   ├── etc
    │   └── manifests
    └── src
        ├── extraction
        ├── interruptible_thread
        ├── package_manager
        ├── package_manager_impl
        ├── package_manager_state
        ├── parsing
        ├── receive
        ├── storage
        ├── test
        ├── transaction
        └── transfer

* Folder `doc` contains the Doxyfile for generating the source code documentation as an HTML page. An additional cmake target `documentation` is created. This is also the input for building the 894 "Demonstrator Design of Functional Cluster Update And Configuration Management" document
* Folder `files` contains any non-source files. Currently only the etc/MANIFEST.json and manifests/system_manifest.arxml are part of this directory.
* Folder `src` contains the source files and private header files.
* Folder `src/test` contains the source files for tests. Currently, only unit tests are implemented.
* Other folders are used to divide the implementation into topic specific modules. Please refer to 894 "Demonstrator Design of Functional Cluster Update And Configuration Management" document for more information.

## 2. Implemented features

See the root README.md file of this FC.

## 3. Known limitations

See the root README.md file of this FC.
