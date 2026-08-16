## Building using Yocto (*BitBake*)

The Log and Trace Functional Cluster is part of the **core-image-apd-devel** image by default.
Follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]) to build an image.

To build the image using an already configured *BitBake* environment, issue this command:

```sh
$ source poky/oe-init-build-env
build$ bitbake core-image-apd-devel
```

After the bitbake build has been succesfully completed, you can check the installed libraries for your machine.
For example, for `MACHINE ??= "qemux86"` you can find the resulting image under `tmp/deploy/images/qemux86` - relative to your yocto build folder.

All Log and Trace related files and libraries can be found by executing the following command.
```sh
$ tree tmp/work/i586-poky-linux/ara-log/git-r0/image
$ # For qemux86
```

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

### Build *ara::log*

```sh
$ source ~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux
$ cd ~
$ mkdir ara-log-build
$ cd ara-log-build
$ cmake ~/autosar_sources/ara-api/log/
$ make -j2
$ # To build the documentation.
$ cmake -DARA_ENABLE_DOXYGEN=ON ~/autosar_sources/ara-api/log/ #Enable documentation target in created Makefiles
$ make documentation
```

### Run unit tests

Currently The Log and Trace unit tests are disabled.

[build]: https://autosar.org/wiki/doku.php?id=apd_user_guide:start
[build-qemu]: https://autosar.org/wiki/doku.php?id=apd_user_guide:build:qemu
[build-sdk]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:sdk:start
[unit-testing]: https://bugzilla.autosar.org/wiki/doku.php?id=personal:davidbrown:unit_testing
