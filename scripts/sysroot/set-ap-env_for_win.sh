#!/bin/bash

# Unmount them first to make sure no old artifacts.
prepare_filesystem() {
	PROC=${AP_ROOT}/proc
	if [ -d "${PROC}" ]
	then
		umount -l ${PROC}
    fi

	SYS=${AP_ROOT}/sys
	if [ -d "${SYS}" ]
	then
		umount -l ${SYS}
	fi
}

# Mouting this to sysroot.
mount -t proc /proc /sysroot/proc
mount -R /sys /sysroot/sys

ldconfig

echo "SDK_PATH        = $SDK_PATH"
echo "AP_ROOT         = $AP_ROOT"
echo "PATH            = $PATH"
echo "LIBRARY_PATH    = $LIBRARY_PATH"
echo "LD_LIBRARY_PATH = $LD_LIBRARY_PATH"