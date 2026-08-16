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

unalias -a
set -eEuo pipefail
trap 's=$?; echo "$0: Error $s on line "$LINENO": $BASH_COMMAND"; exit $s' ERR
IFS=$'\n\t'
shopt -s failglob

usage()
{
	echo "Usage: $(basename "$1") [options] [dir]"
	echo "where [options] are:"
	echo "  -h            print this help summary and exit"
	echo "  -V            print version and exit"
	echo "  -c            check for conformance, but do not reformat"
	echo "  -x <pattern>  ignore paths with this glob pattern when checking"
}

die()
{
	printf "%s\n" "$@"
	exit 1
}

main()
{
	# The default command name can be overridden via an environment variable.
	local CMD=${CLANG_FORMAT_CMD:-clang-format}

	local VERSION="1.0.0"

	local check=0
	local ignore=""
	while getopts :hVcx: opt; do
		case ${opt} in
		h)
			echo "Run ${CMD} recursively on all source code files in the given directory (or '.' if none is given)."
			usage "$0"
			exit 0
			;;
		V)
			echo "$(basename "$0") ${VERSION}"
			exit 0
			;;
		c)
			check=1
			;;
		x)
			ignore="${OPTARG}"
			;;
		\?)
			echo "$0: Invalid option '${OPTARG}'"
			usage "$0"
			exit 1
			;;
		\:)
			echo "$0: Option '${OPTARG}' needs a parameter"
			usage "$0"
			exit 1
			;;
		esac
	done
	shift $((${OPTIND} - 1))

	local -a DIRS=("$@")
	if [ "${#DIRS[@]}" -eq 0 ]; then
		DIRS=(".")
	fi

	local CLANG_FORMAT="$(type -P "${CMD}")" || true
	if [ -z "${CLANG_FORMAT}" ]; then
		die "ERROR: No '${CMD}' found in PATH"
	fi

	local -A supported_versions
	supported_versions=(["10.0.0"]="1" ["10.0.1"]="1")

	local CLANG_VERSION=$("${CLANG_FORMAT}" -version | sed 's/^.*version \([0-9.]*\).*$/\1/')

	local found="${supported_versions[${CLANG_VERSION}]-0}"
	if [ "$found" != "1" ]; then
		echo "WARNING: Found unsupported version of '${CMD}': ${CLANG_VERSION}"
		echo "WARNING: Unsupported versions might yield unexpected results, so proceed with caution!"
		echo "WARNING:"
		echo "WARNING: Supported versions are:"
		for ver in "${!supported_versions[@]}"; do
			echo "WARNING: $ver"
		done
		if [ "$check" -ne 1 ]; then
			read -rsp $'Press any key to continue, or Ctrl-c to abort...\n' -n1 key
		fi
	fi

	local fmtout
	local -a badfiles=()
	for DIR in "${DIRS[@]}"; do
		if [ "$check" -eq 1 ]; then
			while IFS= read -d $'\0' -r file; do
				[[ $file == $ignore ]] && continue

				if fmtout="$(${CLANG_FORMAT} ${file})"; then
					if ! cmp -s "$file" <<< "${fmtout}"; then
						badfiles+=("$file")
					fi
				else
					die "ERROR: ${CLANG_FORMAT} failed with $? while processing '${file}'"
				fi
			done < <(find "${DIR}" \( -name "*.h" -o -name "*.cpp" -o -name "*.c" \) -not -path "*/.git/*" -print0)
		else
			find "${DIR}" \( -name "*.h" -o -name "*.cpp" -o -name "*.c" \) -not -path "*/.git/*" -print0 | xargs -0 "${CLANG_FORMAT}" -i
		fi
	done

	if [ "$check" -eq 1 ]; then
		if [ "${#badfiles[@]}" -eq 0 ]; then
			echo "All C++ files in (${DIRS[@]}) are formatted correctly."
		else
			echo "C++ files in (${DIRS[@]}) with invalid formatting are:"
			printf "%s\n" "${badfiles[@]}" | sort
			die "ERROR: Found ${#badfiles[@]} C++ files with invalid formatting. Please run $(basename "$0") on them."
		fi
	fi
}

main "$@"
