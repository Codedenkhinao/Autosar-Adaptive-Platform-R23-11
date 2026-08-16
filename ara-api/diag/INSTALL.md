## Installation instructions

Comprehensive documentation is available at [AUTOSAR Wiki section 'Building Adaptive Platform Demonstrator software'][Wiki-start].
A snapshot of the Wiki will be available in the release archive as well.

[Wiki-start]: https://www.autosar.org/wiki/doku.php?id=ap_dev_guide:build:start


## Building *Diagnostic Manager*

### Using Yocto (*BitBake*)

The *Diagnostic Manager* is compiled for and installed in the *core-image-apd-minimal* image by default.
Use image *core-image-apd-devel* to get further development support like e.g. SSH access.

To build the image using the already configured *BitBake* environment issue this command:

    $ source poky/oe-init-build-env
    build$ bitbake core-image-apd-devel

You can find the resulting image under `./tmp/deploy/images/qemux86`.

Issue the following command to only build *Diagnostic Manager*:

    build$ bitbake -c compile diagnostic-manager

#### Starting QEMU

To start the image using QEMU issue the following command:

    build$ runqemu qemux86 core-image-apd-devel nographic kvm

Login using SSH:

    $ ssh root@192.168.7.2

Within the rootfs, the *Diagnostic Manager* can be found in folder `/opt/DiagnosticManager`.
The Diagnostics example applications are found in `/opt/calculator` and `/opt/seedkey/`.


### Using pre-build *AUTOSAR SDK*

It is possible to download a pre-build SDK from AUTOSAR and use that to develop applications as well as functional clusters.
Please refer to [AUTOSAR Wiki section 'Building/using a Yocto SDK for application development'][Wiki-SDK] for details.

There is also a [SDK test script][git-SDK-test] available as an example for SDK usage.

[Wiki-SDK]: https://bugzilla.autosar.org/wiki/doku.php?id=ap_dev_guide:build:sdk
[git-SDK-test]: https://code.autosar.org/tf-apd/yocto-layers/blob/master/meta-ara/scripts/test_sdk.sh

#### Install packages

    # apt-get update
    # apt-get install git-core

#### Install and setup the SDK

    $ chmod +x poky-glibc-x86_64-ara-sdk-i586-toolchain-<version>.sh
    $ ./path/to/poky-glibc-x86_64-ara-sdk-i586-toolchain-<version>.sh -d ~/autosar-ap-sdk/<version>
    $ source ~/autosar-ap-sdk/<version>/environment-setup-i586-poky-linux

#### Get the sources

    $ cd ~
    $ mkdir autosar-ap-sources
    $ cd autosar-ap-sources
    $ git clone git@code.autosar.org:tf-apd/ara-api.git
    $ git clone git@code.autosar.org:tf-apd/sample-applications.git

#### Build *Diagnostic Manager*

    $ cd ~/autosar-ap-sources/ara-api/diag
    $ mkdir build
    $ cd build
    $ export ARA_GENERATOR_DIR="$OECORE_NATIVE_SYSROOT/usr/share/ara-gen"
    $ cmake -DPLUGIN_dcm_calculator_plugin_typed=ON ../diagnostic-manager/
    $ make DESTDIR=$OECORE_TARGET_SYSROOT

#### Build *Diagnostic Manager* unit tests

    $ cd ~/autosar-ap-sources/ara-api/diag
    $ mkdir build
    $ cd build
    $ export ARA_GENERATOR_DIR="$OECORE_NATIVE_SYSROOT/usr/share/ara-gen"
    $ cmake -DPLUGIN_dcm_calculator_plugin_typed=ON -DBUILD_PAADS_TESTS=ON ../diagnostic-manager/
    $ make DESTDIR=$OECORE_TARGET_SYSROOT
