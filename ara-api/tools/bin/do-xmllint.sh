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
	echo "  -h  print this help summary and exit"
	echo "  -V  print version and exit"
	echo "  -c  check for conformance, but do not reformat"
}

die()
{
	echo "$@"
	exit 1
}

format()
{
	"$1" <<-'HERE' /dev/fd/0 "$2"
		<?xml version="1.0"?>
		<xsl:stylesheet xmlns:xsl="http://www.w3.org/1999/XSL/Transform" xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" version="1.0">
		  <!-- Use standard formatting when writing out -->
		  <xsl:output omit-xml-declaration="no" indent="yes" encoding="UTF-8"/>
		  <xsl:strip-space elements="*"/>

		  <!-- Identity Template -->
		  <!-- Whenever you match any node or any attribute... -->
		  <xsl:template match="node()|@*">
		    <!-- ...copy the current node... -->
		    <xsl:copy>
		      <!--- including any attributes and any child nodes it has -->
		      <xsl:apply-templates select="node()|@*"/>
		    </xsl:copy>
		  </xsl:template>

		  <!-- Remove attribute "UUID" from all nodes -->
		  <xsl:template match="*/@UUID"/>

		  <!-- Remove attribute "T" from all nodes -->
		  <xsl:template match="*/@T"/>

		  <!-- Remove attribute "S" from all nodes -->
		  <xsl:template match="*/@S"/>
		</xsl:stylesheet>
		HERE
}

main()
{
	local CMD=xsltproc

	local VERSION="1.0.0"

	local check=0
	while getopts :hVc opt; do
		case ${opt} in
		h)
			echo "Run ${CMD} recursively on all ARXML files in the given directory (or '.' if none is given)."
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

	local XSLTPROC="$(type -P "${CMD}")" || true
	if [ -z "${XSLTPROC}" ]; then
		echo "ERROR: No '${CMD}' found in PATH"
		exit 1
	fi

	local fmtout
	local tmpout
	local -a badfiles=()
	for DIR in "${DIRS[@]}"; do
		while IFS= read -d $'\0' -r file; do
			if [ "$check" -eq 1 ]; then
				if fmtout="$(format ${XSLTPROC} ${file})"; then
					if ! cmp -s "${file}" <<< "${fmtout}"; then
						badfiles+=("$file")
					fi
				else
					die "ERROR: ${XSLTPROC} failed with $? while processing '${file}'"
				fi
			else
				tmpout=$(mktemp)
				format "${XSLTPROC}" "${file}" > "${tmpout}" || die "ERROR: ${XSLTPROC} failed with $? while processing '${file}'"
				mv "${tmpout}" "${file}"
			fi
		done < <(find "${DIR}" -name "*.arxml" -not -path "*/.git/*" -print0)
	done

	if [ "$check" -eq 1 ]; then
		if [ "${#badfiles[@]}" -eq 0 ]; then
			echo "All ARXML files in (${DIRS[@]}) are formatted correctly."
		else
			echo "ARXML files in (${DIRS[@]}) with invalid formatting are:"
			printf "%s\n" "${badfiles[@]}" | sort
			die "ERROR: Found ${#badfiles[@]} ARXML files with invalid formatting. Please run $(basename "$0") on them."
		fi
	fi
}

main "$@"
