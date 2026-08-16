# ARA Generator

This is the generator component for AUTOSAR Adaptive Platform.

## Table of Contents
- [ARA Generator](#ara-generator)
  - [Table of Contents](#table-of-contents)
  - [Schema support](#schema-support)
  - [Folder structure](#folder-structure)
  - [Implemented features](#implemented-features)
  - [Known limitations](#known-limitations)

## Schema support

Supported schema versions by Demonstrator Platform release

| Demonstrator Release | Supported schema       |
| -------------------- | ---------------------- |
| **R19-11**           | v45, v47               |
| **R19-11-1**         | v45, v47, v48          |
| **R20-11**           | v45, v47, v48, v49_dev |
| **R20-11-1**         | v45, v47, v48, v49     |
| **R21-11**           | v47, v48, v49, v50_dev |
| **R21-11-1**         | v47, v48, v49, v50     |
| **R22-11**           | v48, v49, v50, v51_dev |

## Folder structure

The folder structure is the following:

```
ara-gen
├── cmake
├── doc
│   └── images
├── generator
│   ├── cli
│   ├── generator
│   │   └── lib_binding
│   ├── intermediate_model
│   │   ├── communication_management
│   │   │   └── ara_com_deployment
│   │   │       ├── dds
│   │   │       ├── someip
│   │   │       └── user_defined
│   │   ├── execution_management
│   │   ├── persistency
│   │   ├── test
│   │   ├── types
│   │   └── utils
│   ├── parser
│   │   ├── schema
│   │   ├── v49
│   │   └── v50
│   ├── templates
│   ├── test
│   └── views
│       ├── dds
│       ├── someip
│       └── user_defined
└── scripts
```

*  `cmake` contains required cmake files for including the generator in demonstrator builds.
*  `doc` contains further documentation of the generator.
*  `generator` contains the generator sources.
*  `generator/test` contains test input files and the corresponding expected output.
*  `scripts` contains additional scripts.

## Implemented features

The generator currently supports the generation of the following:
*  CommunicationManagement (data types, interfaces and protocol configurations)
*  ExecutionManagement (execution manifests)

## Known limitations

*  ApplicationRecordDataTypes with optional elements
*  Method arguments of type "InOut"
