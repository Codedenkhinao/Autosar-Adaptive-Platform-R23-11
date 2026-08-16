## Installation instructions

Comprehensive documentation is available at [AUTOSAR Adaptive Platform Demonstrator User Guide][Wiki-start].
A snapshot of the Wiki will be available in the release archive as well.

### Building *Identity and Access Management*

#### Using yocto

Documentation on how to use yocto to build targets is available [here][wiki-yocto].

The IAM is part of the *core-image-apd-minimal*.
If tests shall be included use the *core-image-apd-devel* image instead.

The commands to build those images in an already configured *yocto* environment include:

```sh
$ source poky/oe-init-build-env
build$ bitbake core-image-apd-minimal # or -devel
```

The access manager executable is installed to `/opt/access-manager` on the target and to `build/tmp/work/<your architecture>/ara-iam/<version>/image/opt/access-manager` in your local yocto build folder.

#### Using the *AUTOSAR SDK*

Documentation on how to use the AUTOSAR SDK for local builds is available [here][wiki-sdk].

The steps that follow installing and sourcing the SDK environment shell script include:

<!-- TODO: Add code snippet of how to use SDK locally without using Docker Setup -->


##### Run unit tests

Please see [the wiki][unit-testing] for information on how to setup docker on your machine, load an image that fits to your `~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux` file etc.

Especially make sure that you have a docker container with the image fitting to your SDK available.
Here, the name ara-apd:test is mandatory and shall not be changed. Else the dock target won't find the container

```sh
$ docker import /path/to/poky/build/tmp/deploy/images/qemux86/core-image-apd-devel-qemux86.tar.bz2 ara-apd:test
```

If you want to specify gtest parameters, call cmake with the optional parameter `-DARA_TEST_ARGS="<gtest_param>"`:

```sh
$ cmake -DARA_RUN_TESTS=ON -DARA_TEST_ARGS="--gtest_color=yes" -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ..
$
$ make -j4 [-B]
$
$ # once for the test session, it starts the docker container
$ make dock
$
$ # if you want the dlt-daemon running for reduced time taken by the executables
$ make rundlt
$
$ make test
$ ctest -V  # more verbose output
$ ctest [-V] -R apd-per-test(fileaccess|key-value-storage|kvsparser|kvstype)  # to run some specific test [in verbose mode]
$ make ARGS="-V" test  # basically the same as above
$
$ # kill the container if you are finished with your session
$ make undock
```

The test target might hang for a few seconds which is due to the DLT daemon not running on your system.

[Wiki-start]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:start
[wiki-yocto]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:build:start
[wiki-sdk]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:build:start
[unit-testing]: https://bugzilla.autosar.org/wiki/doku.php?id=personal:davidbrown:unit_testing
