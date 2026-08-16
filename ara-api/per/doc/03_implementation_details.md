Implementation Details {#implementation_details}
=================================================

# Deviations

The classes KeyValueStorage and FileStorage are currently implemented as abstract classes.
# Database format {#database_format}

The database is currently implemented using Json, but the public API leaves the implementation open, it could as well be XML or
anything else.

The used Json schema is defined here:
ara-api/per/files/config/json-schema/kvs-json-schema.json

The schema defines the supported keys, supported types, and the ranges of the types.

A simple example database:
```Json
[
    {
        "key": "int8array",
        "value": {
            "sint8[]": [2,4,-55]
        },
        "checksum": 3612473348
    },
    {
        "key": "hello-key-string",
        "value": {
            "string": "hello-adaptive!"
        },
        "checksum": 2525760749,
        "documentation":"some documentation about this element"
    }
]
```
- Key : This is the key used for searching the stored value
- Value: This is the actual stored value. (A json object)   
  * This value can be any of the supported types, eg. uint8,16,32, ..., string, object)   
  * Arrays are marked with []   
  * Object is a special value, which denotes that the value stored is actually an   
  * object, which may contain more object, object arrays, or plain types.   
  * This allows arbitrary deep tree structures.   
- Checksum: In this implementation, this is a crc32 calculated over the Json representation of a key-value pair.
- Documentation: The schema allows storing some documentation about the stored value. This is intended for manual saving of meta-data, which is not used in any way by the implementation, nor there is no API to read or write this data.

