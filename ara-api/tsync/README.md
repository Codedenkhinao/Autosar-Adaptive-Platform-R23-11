## TOC
1. Folder structure
2. Implemented features
3. Known limitations


## 1. Folder structure

This C++ code intends to show the *Time Synchronization* demonstrator.
The folder structure is:

    tsync
    ├── doc
    ├── files
    │   ├── cmake
    │   └── pkgconfig
    ├── include
    │   ├── public
    │   │   └── ara
    │   │      └── tsync
    │   │          └── internal
    │   └── private
    ├── src
    └── test

*  Folder `doc` contains documentation fragments that are part of the generated FCDDesign document.
*  Folder `files/cmake` contains custom CMake modules installed by the project.
*  Folder `files/pkgconfig` contains template pkg-config files for installation by the project.
*  Folder `include/public` contains the public headers and the internal implementation headers.
*  Folder `include/private` contains headers that define interfaces between different portions of the overall project.
*  Folder `src` contains source files of the ARA TSYNC implementation.
*  Folder `test` contains unit tests for the implemented classes.


## 2. Implemented features

The list of implemented features can be found in the document "Demonstrator Design of Functional Cluster Time Synchronization", especially in chapter "2 Overview on architecture".


## 3. Known limitations

The list of known limitations can be found in chapter "1.1 Known limitations" from the document "Demonstrator Design of Functional Cluster Time Synchronization".
