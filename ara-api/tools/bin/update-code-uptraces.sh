#!/bin/bash

#  --------------------------------------------------------------------------
#  |              _    _ _______     .----.      _____         _____        |
#  |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
#  |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
#  |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
#  |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
#  |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
#  |                              . _ _  .                                  |
#  --------------------------------------------------------------------------
#
#  All Rights Reserved.
#  Any use of this source code is subject to a license agreement with the
#  AUTOSAR development cooperation.
#  More information is available at www.autosar.org.
#
#  Disclaimer
#
#  This work (specification and/or software implementation) and the material
#  contained in it, as released by AUTOSAR, is for the purpose of information
#  only. AUTOSAR and the companies that have contributed to it shall not be
#  liable for any use of the work.
#
#  The material contained in this work is protected by copyright and other
#  types of intellectual property rights. The commercial exploitation of the
#  material contained in this work requires a license to such intellectual
#  property rights.
#
#  This work may be utilized or reproduced without any modification, in any
#  form or by any means, for informational purposes only. For any other
#  purpose, no part of the work may be utilized or reproduced, in any form
#  or by any means, without permission in writing from the publisher.
#
#  The work has been developed for automotive applications only. It has
#  neither been developed, nor tested for non-automotive applications.
#
#  The word AUTOSAR and the AUTOSAR logo are registered trademarks.
#  --------------------------------------------------------------------------

# Update all uptrace statements in the given files with current fingerprints.

unalias -a
set -eEuo pipefail
trap 's=$?; echo "$0: Error $s on line "$LINENO": $BASH_COMMAND"; exit $s' ERR
IFS=$'\n\t'
shopt -s failglob

specfile=${1:-}

echoerr()
{
    printf "%s " "$@" >&2
    printf "\n"
}

usage()
{
    echoerr "Usage: $(basename "$1") <spec fingerprints file> <source files...>"
}

if [ -z "${specfile}" ]; then
    echoerr "Missing arguments"
    usage "$0"
    exit 1
fi

if [ ! -r "${specfile}" ]; then
    echoerr "Not readable: '${specfile}'"
    usage "$0"
    exit 1
fi

shift
if [ $# -eq 0 ]; then
    echoerr "Missing source files"
    usage "$0"
    exit 1
fi

declare -A specitems=()

echo "Reading specitems from $specfile..."
while IFS= read -r line; do
    IFS=' ' read -r specid fingerprint <<< "$line"

    specitems["$specid"]="$fingerprint"
done < <(jq -r 'to_entries | map(.value | to_entries[]) | map(.key as $k | .value as $v | $k + " " + $v) | .[]' "$specfile")
echoerr "Read ${#specitems[@]} specitems."

for f in "$@"; do
    echoerr "Updating $f..."

    # There are both SWS_* and ASWS_* items that need to be considered.
    items=$(grep -oP "@uptrace{\KA?SWS_[A-Z]*_[0-9]*" "$f") || true
    if [ -z "$items" ]; then
        continue
    fi
    tmp=($items)
    echoerr "  Found ${#tmp[@]} uptraces in $f"

    for i in $items; do
        newfp=${specitems["$i"]-}
        # For now, leave fingerprints alone for spec items that do not exist.
        if [ -n "$newfp" ]; then
            sed -i "s/@uptrace{$i.*/@uptrace{$i, $newfp}/" "$f"
        else
            echoerr "  Uptraced spec item '$i' not found in SWS"
        fi
    done
done
