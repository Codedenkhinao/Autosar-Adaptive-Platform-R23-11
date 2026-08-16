# TOC

1. Folder structure
2. Implemented features
3. Known limitations

## 1. Folder structure

This C++ code intends to show the *Communication Management* demonstrator.
The folder structure is:

├── doc
│   ├── images
│   └── misc
│       └── architecture
├── files
│   └── cmake
├── include
│   └── public
│       └── ara
│           └── com
│               └── internal
│                   ├── dds
│                   │   ├── proxy
│                   │   └── skeleton
│                   ├── e2e
│                   │   ├── proxy
│                   │   └── skeleton
│                   ├── proxy
│                   ├── skeleton
│                   └── vsomeip
│                       ├── proxy
│                       └── skeleton
├── libe2e
│   ├── files
│   │   └── pkgconfig
│   ├── include
│   │   └── public
│   │       └── ara
│   │           └── com
│   │               └── e2e
│   └── src
├── libe2exf
│   ├── files
│   │   ├── manifests
│   │   └── pkgconfig
│   ├── include
│   │   └── public
│   │       └── ara
│   │           └── com
│   │               └── e2exf
│   └── src
│       └── test
│           └── unit_tests
│               ├── config
│               ├── scripts
│               └── src
└── src
  ├── libara_com
  ├── libara_ddsbinding
  │   ├── cmake
  │   ├── skeleton
  │   └── test
  │       ├── integration
  │       │   ├── Event
  │       │   ├── FindService
  │       │   └── StartFindService
  │       └── uts
  │           ├── proxy
  │           └── skeleton
  └── libara_vsomeipbinding
      ├── skeleton
      └── test

* Folder `doc` contains the documentation of all implemented classes.
* Folder `include` contains the API definitions of ARA COM and the internal implementation headers.
* Folder `src` contains the source files of the ARA COM implementation.
* Folders `libcrc`, `libe2e`, `libe2exf` contain libraries used by
   the *Communication Management* demonstrator

## 2. Implemented features

The list of implemented features can be found in document "Demonstrator Design of Functional Cluster Communication Management" (especially in chapter "2.1 Design approach/Design principles").

## 3. Known limitations

The list of known limitations and deviations can be found respectively in chapter "1.1 Known limitations" and "1.2 Deviations from specification" from document "Demonstrator Design of Functional Cluster Communication Management"
