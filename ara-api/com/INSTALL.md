# Installation instructions

Comprehensive documentation is available at [AUTOSAR Wiki section 'Building Adaptive Platform Demonstrator software'][Wiki-start].
A snapshot of the Wiki will be available in the release archive as well.

[Wiki-start]: https://www.autosar.org/wiki/doku.php?id=ap_dev_guide:build:start

## Building *Communication Management*

### Using Yocto to build QEMU image (*BitBake*)

The *ARA COM* (shared) library is compiled in the `core-image-apd-minimal` image by default.
Follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]) to build an image.

[build]: https://www.autosar.org/wiki/doku.php?id=ap_dev_guide:build:start
[build-qemu]: https://www.autosar.org/wiki/doku.php?id=apd_user_guide:build:qemu

To build the image using an already configured *BitBake* environment, issue this command:

```bash
$ source poky/oe-init-build-env
build$ bitbake core-image-apd-minimal
```

After *BitBake* build has been succesfully completed, you can check the installed library in the sysroots for your machine.

For example, if target is configured as `MACHINE ??= "qemux86"` in `build/conf/local.conf`, the library should be present in `/path/to/build/tmp/sysroots/qemux86/usr/lib/libara_com.a`

The resulting image (for `MACHINE ??= "qemux86"`) is located in `/path/to/build/tmp/deploy/images/qemux86`.

If you want to remove the library from the image, edit `yocto-layers/meta-ara/recipes-core/images/core-image-apd-minimal.bb` and remove `ara-com` from the `IMAGE_INSTALL` variable.

### Run *Communication Management* sample applications on QEMU

Comprehensive documentation is available at [AUTOSAR Wiki 'Using Communication Management Sample Applications'][run-cm-sample-applications].

[run-cm-sample-applications]: https://bugzilla.autosar.org/wiki/doku.php?id=ap_dev_guide:sample_apps:cm

#### Build radar minimal image

```bash
build$ bitbake core-image-apd-minimal-radar
```

#### Build fusion minimal image

```bash
build$ bitbake core-image-apd-minimal-fusion
```

#### For “minimal” images use

In the first terminal:

```bash
build$ runqemu qemux86 core-image-apd-minimal-radar qemuparams="-net socket,mcast=224.244.224.245:30491"
```

In the second terminal:

```bash
build$ runqemu qemux86 core-image-apd-minimal-fusion qemuparams="-net socket,mcast=224.244.224.245:30491"
```

#### Generating documentation for ara::com

If the CMake option *ARA_ENABLE_DOXYGEN* is passed, a CMake run will also generate a make target for creating documentation of ara::com using doxygen.

This is achieved by simply calling the following command.

```bash
make documentation
```

Obviously, doxygen has to be installed on the machine.
