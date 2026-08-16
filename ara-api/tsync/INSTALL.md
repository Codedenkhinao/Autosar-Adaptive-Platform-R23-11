## Building using Yocto (*BitBake*)

Timesync is part of the **core-image-apd-devel** image by default.
Follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]) to build an image.

To build the image using an already configured *BitBake* environment, issue this command:

```sh
$ source poky/oe-init-build-env
build$ bitbake core-image-apd-devel
```

After the bitbake build has been succesfully completed, you can check the installed libraries for your machine.
For example, for `MACHINE ??= "qemux86"` you can find the resulting image under `tmp/deploy/images/qemux86` - relative to your yocto build folder.

All time-sync related files and libraries can be found by executing the following command.
```sh
$ tree tmp/work/i586-poky-linux/ara-tsync/git-r0/image
$ # For qemux86
```

Example applications are located in `/opt/tsync_daemon` and `/opt/tsync_consumer` after booting the image.
The unit tests are also part of the `core-image-apd-devel` image and are installed to `/usr/share/tests`.

## Building using *AUTOSAR SDK*

As an alternative you can use the *AUTOSAR SDK* for building the *TSync* library.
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

### Build *TSYNC*

```sh
$ source ~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux
$ cd ~
$ mkdir ara-tsync-build
$ cd ara-tsync-build
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/ara-api/tsync/
$ make -j2
$ make documentation #optionally, specify the cmake flag -DARA_ENABLE_DOXYGEN=ON
$ cd ~
$ mkdir sample-tsync-build
$ cd sample-tsync-build
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/sample-applications/tsync_examples/
$ make
```

### Run unit tests

Since tsync has no dependencies to other functional clusters and the unit tests are properly done by mocking the dependencies, they can be compiled for the host and also executed there.

[build]: https://autosar.org/wiki/doku.php?id=apd_user_guide:start
[build-qemu]: https://autosar.org/wiki/doku.php?id=apd_user_guide:build:qemu
[build-sdk]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:sdk:start
[unit-testing]: https://bugzilla.autosar.org/wiki/doku.php?id=personal:davidbrown:unit_testing
