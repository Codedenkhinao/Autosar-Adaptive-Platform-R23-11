# ARA_UCM_NATIVE

## TOC

1. Folder structure
2. Implemented features
3. Usage

## 1. Folder structure

The folder structure is:

```
ara_ucm_native
├── files
```

* Folder `files` contains ara-ucm cmake module for software
packager functionality `add_software_package`

## 2. Implemented features

The cmake module ara-ucm available under the files/cmake directory
provides the user with the software packager functionality
`add_software_package`. Using this cmake function the user
is able to create a software package out of the targeted application.
ara-ucm module also adds a target called `swp` to the applications
build targets so the generated make files for example would have a
target called `swp`.

## 3. Usage

The ara-ucm `add_software_package` usage guide is as following,
In your application cmake the following has to be defined:

```cmake
find_package(ara-ucm REQUIRED)

add_software_package(
    SWP_TARGET ${APP_EXECUTABLE}
    PACKAGE_NAME ${APP_NAME}
    PACKAGE_VERSION "1.0.0"
    ACTION_TYPE "Install"
    APP_MANIFEST "${MANIFEST_PATH}"
    APP_PER "${PER_PATH}"
)
```

* `SWP_TARGET` is the targeted application executable that is going to
be defined by `add_executable` for example.
* `PACKAGE_NAME` is the targeted application name, which will be set
in the manifests.
* `PACKAGE_VERSION` is the targeted application version, which will
be set in the manifests.
* `ACTION_TYPE` is the action of the to be created software package
and it is either install or update or remove.
* `APP_MANIFEST` is the path to the application manifest file to be
included in the package.
* `APP_PER` is the path to the persistency file to be included in
the package.

Building using bitbake, the software package will be created during
the do_compile task of the application.

Building using the SDK and make files, the software package would be
created during the make job or `make swp` could be used to create
the software package.

If any changes occured to the defined `SWP_TARGET` or the `APP_MANIFEST`
or the `APP_PER`, the software package will be re-created automatically
during the build process.
