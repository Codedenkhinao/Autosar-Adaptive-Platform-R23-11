## TOC
1. Folder structure
2. Build instructions
3. Run unit tests
4. Implemented features


## 1. Folder structure

This C++ code implements `E2E Transformer` that is used by communication manager to protect End-To-End communication.
* Folders `include` and `src` contain source files of the *E2EXF* library.
* Folder `doc` contains documentation for the library.
* Folder `files` contain additional files for the library, e.g. `pkg-config` files and sample manifest files.


## 2. Build instructions
NOTE. library depends on `CRC` and `E2E` libraries. They need to be build first.
To build and install the *E2EXF* library execute the following commands:

    $ PREFIX=/usr/local
    $ mkdir <build-folder>
    $ cd <build-folder>
    $ cmake -DCMAKE_PREFIX_PATH=$PREFIX <source-folder>
    $ make
    $ make install

The following libraries will be built and installed during this process:
* *E2EXF* library will be installed under `$PREFIX/lib`.
* The headers files coresponding to the *E2EXF* library will be installed under `$PREFIX/include`.
* `pkg-config` file will be installed to `$PREFIX/share/pkgconfig`.
* Library unit tests will be installed in `$PREFIX/test`.


## 3. Run unit tests

To run unit tests build CRC library first.
Issue following command to run unit tests:

    $ cd <build-folder>
    $ make test


## 4. Implemented features

* Implemented basic E2E transformer functionality.
* Integrated Manifest of R17-10.
