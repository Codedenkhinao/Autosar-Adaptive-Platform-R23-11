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

echoerr()
{
	printf "%s " "$@" >&2
	printf "\n" >&2
}

usage()
{
	echoerr "Usage: $(basename "$1") [options] [dir]"
	echoerr "where [options] are:"
	echoerr "  -h  print this help dummary and exit"
	echoerr "  -V  print the version string and exit"
	echoerr "  -c  check for conformance, but do not reformat"
}

die()
{
	echoerr "$1"
	exit 1
}

format()
{
	local file="$1"

	"${JQ}" '.' "${file}" | unexpand -t 2 --first-only | expand -t 4 \
		| sed --file <(cat <<-END
			# !!! use tabs for indentation in this block !!!
			# put opening braces at separate line
			s/^\([[:space:]]*\)\(".*"\)[[:space:]]*:[[:space:]]*\([\[\{]\)/\1\2:\n\1\3/g
			# deal with empty lists and objects
			s/\n\(.*\)\[[[:space:]]*\]/\n\1\[\n\1\]/g
			s/\n\(.*\){[[:space:]]*}/\n\1{\n\1}/g
		END
		) || die "ERROR: ${JQ} failed with $? while processing '${file}'"
}

main()
{
	local CMD=jq

	local VERSION="1.0.0"

	local check=0
	while getopts :hVc opt; do
		case ${opt} in
		(h)
			echoerr "Run ${CMD} recursively on all JSON files in the given directory (or '.' if none is given)."
			usage "$0"
			exit 0
			;;
		(V)
			echoerr "$(basename "$0") ${VERSION}"
			exit 0
			;;
		(c)
			check=1
			;;
		(:)
			echoerr "$0: Option '${OPTARG}' needs a parameter"
			usage "$0"
			exit 1
			;;
		(\?)
			echoerr "$0: Invalid option '${OPTARG}'"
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

	local JQ="$(type -P "${CMD}")" || true
	if [ -z "${JQ}" ]; then
		die "ERROR: No '${CMD}' found in PATH"
	fi

	local fmtout
	local tmpout
	local -a badfiles=()
	for DIR in "${DIRS[@]}"; do
		while IFS= read -d $'\0' -r file; do
			if [ "$check" -eq 1 ]; then
				if fmtout="$(format ${file})"; then
					if ! cmp -s "${file}" <<< "${fmtout}"; then
						badfiles+=("$file")
					fi
				else
					die "ERROR: ${JQ} failed with $? while processing '${file}'"
				fi
			else
				tmpout=$(mktemp)
				format "$file" > "${tmpout}"
				mv "${tmpout}" "${file}"
			fi
		done < <(find "${DIR}" -name "*.json" -not -path "*/.git/*" -print0)
	done

	if [ "$check" -eq 1 ]; then
		if [ "${#badfiles[@]}" -eq 0 ]; then
			echo "All JSON files in (${DIRS[@]}) are formatted correctly."
		else
			echo "JSON files in (${DIRS[@]}) with invalid formatting are:"
			printf "%s\n" "${badfiles[@]}" | sort
			die "ERROR: Found ${#badfiles[@]} JSON files with invalid formatting. Please run $(basename "$0") on them."
		fi
	fi
}

main "$@"
