# Using DMCommon Library

*DMCommon* library is a collection of interfaces and basic code that is deemed useful for application developers who wish
to implement Plugins for the various extensible aspects of the *Diagnostic Manager*, such as:
1. DID Handling
2. Routine Handling
3. Manufacturer Indication and Confirmation
4. Custom Service Processors

To have a minimal working example:
1. Build DiagnosticManager so that *DMCommon* is built and discoverable in your build tree.
2. Copy the attached `MyDMCommonExampleProject` to a path of your choosing.

... and that's it.

`MyDMCommonExampleProject` builds a shared library that is linked to *DMCommon*, the shared library path can then be added
to *DiagnosticManager's* JSON configuration under `Plugins` to be dynamically loaded.

`DMCommonConfig.cmake` is created through the build and install of *DiagnosticManager*, it publishes the variables ...
* `DMCOMMON_LIBRARIES`: The shared objects that should be linked to have *DMCommon*.
* `DMCOMMON_INCLUDE_DIRS`: The include directories of the library.
... which enable the library to be used.
