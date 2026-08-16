The *apd::rest* implemenation exists of an library without an executable. To build the library, follow one of the guides on [building the Adaptive Platform Demonstrator][build] (e.g. for [QEMU][build-qemu]). Then, after the step

    $ source poky/oe-init-build-env
    build$ bitbake apd-rest-lib

has completed, you can check for the installed files under `build/tmp/work/i586-poky-linux/apd-rest-lib/1.0.0-r0/image`.

Within the rootfs, the *apd::rest* static library *libapd_rest.a* can be found in folder `/usr/lib`. The include files can be found under `/usr/include/apd/rest`.

[build]: https://www.autosar.org/wiki/doku.php?id=ap_dev_guide:build:start
[build-qemu]: https://www.autosar.org/wiki/doku.php?id=ap_dev_guide:build:qemu
