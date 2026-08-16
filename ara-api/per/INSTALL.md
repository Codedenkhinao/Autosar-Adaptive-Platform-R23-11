## Building using Yocto (*BitBake*)

Persistency is part of the **core-image-apd-minimal** image by default.
Follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]) to build an image.

To build the image using an already configured *BitBake* environment, issue this command:

```sh
$ source poky/oe-init-build-env
build$ bitbake core-image-apd-minimal
```

After the bitbake build has been succesfully completed, you can check the installed libraries for your machine.
For example, for `MACHINE ??= "qemux86"` you can find the resulting image under `tmp/deploy/images/qemux86` - relative to your yocto build folder.

All persistency-related files and libraries can be found by executing the following command.
```sh
$ tree tmp/work/i586-poky-linux/ara-per/git-r0/image
$ # For qemux86
```

Example applications are located in `/opt/persistency_demo` and `/opt/persistency_encryption_demo` after booting the image.
The unit tests are part of the `core-image-apd-devel` image only and are installed to `/usr/bintest` and links are added to `/usr/share/test`.

## Building using *AUTOSAR SDK*

As an alternative you can use the *AUTOSAR SDK* for building the *Persistency* library.
Please see the [Yocto SDK guide][build-sdk] in the Autosar wiki for more information.

### Install the *AUTOSAR SDK* (QEMU x86)

```sh
$ chmod +x poky-glibc-x86_64-ara-sdk-i586-toolchain-<version>.sh
$ ./poky-glibc-x86_64-ara-sdk-i586-toolchain-<version>.sh -d ~/autosar-ap-sdk/<version>
$ # You might want to make sure that doxygen and graphviz are installed if you plan to
$ # use the documentation make target. This lets you generate diagrams, too.
$ sudo apt install doxygen graphviz
```

### Get the sources

```sh
$ cd ~
$ mkdir autosar_sources
$ cd autosar_sources
$ git clone git@code.autosar.org:tf-apd/ara-api.git
$ git clone git@code.autosar.org:tf-apd/sample-applications.git
```

### Build *PER*

```sh
$ source ~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux
$ cd ~
$ mkdir ara-per-build
$ cd ara-per-build
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/ara-api/per/
$ make -j2
$ make documentation #optionally, specify the cmake flag -DARA_ENABLE_DOXYGEN=ON
$ cd ~
$ mkdir sample-per-build
$ cd sample-per-build
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/sample-applications/per_examples/persistencydemo
$ make
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/sample-applications/per_examples/persistencyencryptiondemo
$ make
```

### Run unit tests

Please see [the wiki][unit-testing] for information on how to setup docker on your machine, load an image that fits to your `~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux` file etc.

Especially make sure that you have a docker container with the image fitting to your SDK available.
Here, the name ara-apd:test is mandatory and shall not be changed. Else the dock target won't find the container

```sh
$ docker import /path/to/poky/build/tmp/deploy/images/qemux86/core-image-apd-devel-qemux86.tar.bz2 ara-apd:test
```

If you want to specify gtest parameters, call cmake with the optional parameter `-DARA_TEST_ARGS="<gtest_param>"`:

```sh
$ cmake -DARA_RUN_TESTS=ON -DARA_TEST_ARGS="--gtest_color=yes" -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/ara-api/per/
$
$ make -j2 [-B]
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

[build]: https://autosar.org/wiki/doku.php?id=apd_user_guide:start
[build-qemu]: https://autosar.org/wiki/doku.php?id=apd_user_guide:build:qemu
[build-sdk]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:sdk:start
[unit-testing]: https://bugzilla.autosar.org/wiki/doku.php?id=personal:davidbrown:unit_testing
