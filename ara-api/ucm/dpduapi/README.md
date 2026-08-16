# TOC

1. Folder structure
2. Implemented features
3. Known limitations

## 1. Folder structure

The folder structure is:

    dpduapi
    ├── files
    ├── include/public
    └── src

* Folder `dpduapi/include/public` contains public interface definition in interface.h
* Folder `src` contains the source code of library

## 2. Implemented features

The D-PDU API library is implemented based on ISO 22900-2 with the following reduced scope:

### General

* Only MVCI configuration with single MVCI protocol module is supported, i.e one MVCI protocol module to handle the different buses and protocols.
* The library supports only UDS protocol (ISO 14229-1) over CAN bus.
* The library doesn't parse the MVCI module description file (MDF). All the supported ComParams, bus types, protocols and resources are hard-coded.
* The library supports the asynchronous communication mode (Event Callback). The synchronous mode (Polling) is not supported.

### Communication Parameters (ComParams)

One buffer to hold the ComParams is used instead of using two buffers: "working" and "active" buffers.

### Communication Logical Link (CLL)

Only PDU_CLLST_OFFLINE and PDU_CLLST_ONLINE states are supported. Resource locking is not supported.

### Communication Logical Link Processors

* UDS protocol (ISO 14229-1) over CAN bus:

UDS on CAN Processor uses socketcan and CAN ISOTP kernel module for communication.

#### Used CAN interface

To define another device name as "can0" set the environmental variable UCM_DPDUAPI_DEVICE_NAME

### Communication Primitive (ComPrimitive)

Only PDU_COPT_SENDRECEIV ComPrimitive type is supported.

## 3. Known limitations

### Supported D-PDU API functions

| D-PDU API functions | Supported (yes, reduced, no) | comment |
| --------------- | --- | ------- |
| PDUConstruct | yes | |
| PDUDestruct | yes | |
| PDUModuleConnect | yes | |
| PDUModuleDisconnect | yes | |
| PDUGetModuleIds | yes | |
| PDUGetVersion | no | |
| PDUGetResourceIds | no | |
| PDUDestroyItem | yes | |
| PDUGetResourceStatus | no | |
| PDUCreateComLogicalLink | yes | |
| PDUDestroyComLogicalLink | yes |
| PDUConnect | yes |
| PDUDisconnect | yes |
| PDURegisterEventCallback | yes |
| PDUGetEventItem | yes |
| PDUStartComPrimitive | yes |
| PDUGetComParam | yes |
| PDUSetComParam | reduced | only UINT32 supported |
| PDUGetLastError | no |
| PDUGetUniqueRespIdTable | yes |
| PDUSetUniqueRespIdTable | yes |
| PDUIoCtl | no |
| PDUGetObjectId | no |
| PDUCancelComPrimitive | no |
| PDUGetTimestamp | no |
| PDUGetStatus | no |
| PDUGetConflictingResources | no |
| PDULockResource | no |
| PDUUnlockResource | no |
