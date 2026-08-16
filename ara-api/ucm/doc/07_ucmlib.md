UCM library functions
=====================

UCM library provides package receive and extraction functions.

\htmlonly
![Package Manager - class diagram](images/ucm_lib.svg)
\endhtmlonly
\image latex ucm_lib.pdf "UCM library" width=16cm

# Crypto

Crypto library implements a simple wrapper to botan library functions.

# Extract

The package archive format used in the demonstrator is
implementation specific. The extraction is implemented using
the POCO library.

# Transfer {#transfer}

The transfer implementation covers the traditional transmission of an
update package to an ECU via UDS diagnostics using the UCM service
methods TransferStart, TransferData and TransferExit.

The service shall support concurrent uploads by multiple clients, therefore
the design is separated into multiple classes and interfaces.
The incoming service interface request is received by the package manager
or vehicle package manager and forwarded to an
individual object instance of SoftwarePackageData retrieved from
ThreadSafeMapOfSharedPtrs which maps package objects by transfer ids.

Upon receiving a TransferStart, the SoftwarePackageDataFactory generates a new
TransferId using SerialIDGenerator, instantiates a new SoftwarePackageData
object and maps both in a
data structure. It then calls TransferStart on the new object with parameter
size forwarded from the original request. The TransferId is hidden from the
instance object and only used inside the ThreadSafeMapOfSharedPtrs to map subsequent
incoming calls to TransferData and TransferExit to the related instance object.
The size value is stored inside the instance object and it opens a file handle
for storing the data. The transfer state is set to Transferring as shown in the
following picture and the function returns. The PackageManager's
TransferStart then creates the client return value by combining the generated
TransferId with the result of the object instance call TransferStartSuccessType
to a TransferStartReturnType.

If TransferData or TransferExit is now called at PackageManager or VPM, it
looks up the instance object associated with the provided TransferId,
calls the objects TransferData or TransferExit methods and returns the
objects result to the client. If no instance object is found, an error is
directly returned to the client, therefore this transition is not included
in the instance state machine.

A TransferInstance object in state Transferring has to keep track of and
compare size of the incoming data in TransferData to the expected size set on
TransferStart. It has to detect overflow of data as well as a TransferExit
without enough data transmitted before. If the size matches it will move to
Transferred state, otherwise to Error state.
