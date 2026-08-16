## Building using Yocto (*BitBake*)

PHM is part of the **core-image-apd-minimal** image by default.
Follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]) to build an image.

To build the image using an already configured *BitBake* environment, issue this command:

```sh
$ source poky/oe-init-build-env
build$ bitbake core-image-apd-devel
```

After the bitbake build has been succesfully completed, you can check the installed libraries for your machine.
For example, for `MACHINE ??= "qemux86"` you can find the resulting image under `tmp/deploy/images/qemux86` - relative to your yocto build folder.

All phm-related files and libraries can be found by executing the following command.
```sh
$ tree tmp/work/i586-poky-linux/ara-phm/1.0-r0/image
$ # For qemux86
```

Example application is located in `/opt/phm_demo` after booting the image.

## Building using *AUTOSAR SDK*

As an alternative you can use the *AUTOSAR SDK* for building the *Platform Health Management* library.
Please see the [Yocto SDK guide][build-sdk] in the Autosar wiki for more information.

### Install the *AUTOSAR SDK* (QEMU x86)

```sh
$ chmod +x poky-glibc-x86_64-ara-sdk-i586-toolchain-<version>.sh
$ ./poky-glibc-x86_64-ara-sdk-i586-toolchain-<version>.sh -d ~/autosar-ap-sdk/<version>
```

### Get the sources

```sh
$ cd ~
$ mkdir autosar_sources
$ cd autosar_sources
$ git clone git@code.autosar.org:tf-apd/ara-api.git
$ git clone git@code.autosar.org:tf-apd/sample-applications.git
```

### Build *PHM*

```sh
$ source ~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux
$ cd ~
$ mkdir ara-phm-build
$ cd ara-phm-build
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/ara-api/phm/
$ make -j2
$ cd ~
$ mkdir sample-phm-build
$ cd sample-phm-build
$ cmake -DCMAKE_INSTALL_PREFIX=$OECORE_TARGET_SYSROOT/usr/ ~/autosar_sources/sample-applications/phm_examples/
$ make
```


[build]: https://autosar.org/wiki/doku.php?id=apd_user_guide:start
[build-qemu]: https://autosar.org/wiki/doku.php?id=apd_user_guide:build:qemu
[build-sdk]: https://bugzilla.autosar.org/wiki/doku.php?id=apd_user_guide:sdk:start
