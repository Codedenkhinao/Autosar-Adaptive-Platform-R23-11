## TOC
1. Folder structure
2. Build instructions
3. Implemented features


## 1. Folder structure

This C++ code implements `state machine` and `profiles` for End-To-End communication protection.
* Folders `include` and `src` contain source files of the *E2E* library.
* Folder `doc` contains documentation for the library.
* Folder `files` contain additional files  for the library, e.g. `pkg-config` files.


## 2. Build instructions
NOTE. library deppends on *CRC* library. It needs to be build first.
To build and install the *E2E* library execute the following commands:

    $ PREFIX=/usr/local
    $ mkdir <build-folder>
    $ cd <build-folder>
    $ cmake -DCMAKE_PREFIX_PATH=$PREFIX <source-folder>
    $ make
    $ make install

The following libraries will be built and installed during this process:
* *E2E* library will be installed under `$PREFIX/lib`.
* The headers files coresponding to the *E2E* library will be installed under `$PREFIX/include`.
* `pkg-config` file will be installed to `$PREFIX/share/pkgconfig`.


## 3. Implemented features

* State machine that is used in E2E communication protection on sender and reciever sides.
* Profiles 04, 05, 06, 07, 11 and 22.
