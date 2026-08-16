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

# Show the invalid and missing uptraces for a given Functional Cluster.

unalias -a
set -eo pipefail
IFS=$'\n\t'
shopt -s nullglob

usage()
{
    echo "Usage: $(basename "$1") <CSV file> <spec fingerprint file> <fc>"
}

main()
{
    local csvfile=$1
    local specfile=$2
    # Strip any trailing '/' that may have been added by auto-completion.
    local fc=${3%%/*}


    if [ -z "$csvfile" ]; then
        echo "Missing CSV file argument"
        usage "$0"
        exit 1
    fi

    if [ -z "$specfile" ]; then
        echo "Missing fingerprint file argument"
        usage "$0"
        exit 1
    fi

    if [ -z "$fc" ]; then
        echo "Missing FC argument"
        usage "$0"
        exit 1
    fi


    # Mapping from Functional Cluster shortname to the module prefix
    declare -rA prefix_map=(
        ["com"]="CM"
        ["core"]="CORE"
        ["crypto"]="CRYPT"
        ["diag"]="DM"
        ["exec"]="EM"
        ["iam"]="IAM"
        ["idsm"]="AIDSM"
        ["log"]="LOG"
        ["nm"]="ANM"
        ["per"]="PER"
        ["phm"]="PHM"
        ["rest"]="REST"
        ["tsync"]="TS"
        ["ucm"]="UCM"
    )
    id_prefix="SWS_${prefix_map[$fc]}_"
    if [ "$id_prefix" = "SWS__" ]; then
        echo "No such FC: '$fc'"
        usage "$0"
        exit 1
    fi


    declare -A specitems

    echo "Reading specitems for FC ara::${fc} from $specfile..."
    while IFS= read -r csvline; do
        IFS=' ' read -r specid fingerprint <<< "$csvline"

        specitems["$specid"]="$fingerprint"
    done < <(jq --arg id_prefix "$id_prefix" -r 'to_entries | map(.value | to_entries[]) | map(select( .key | startswith($id_prefix) )) | map(.key as $k | .value as $v | $k + " " + $v) | .[]' "$specfile")
    total_items=${#specitems[@]}
    echo "Read ${total_items} specitems for FC ara::${fc}."


    total_uptraces=0
    valid_uptraces=0
    invalid_uptraces=0
    declare -A invalids=()
    declare -a valid_traced_items=()

    echo
    echo "Reading uptraces for FC ara::${fc} from $csvfile..."
    while IFS= read -r csvline; do
        # CSV header is:
        # TraceItem;Repository;FilePath;Line;Function;UptraceID;SpecFingerprint;SvnRev;CodeUptraceFingerprint;Matches;LastSvnMatch;State

        # The '_dummy' is for capturing the trailing ';'
        IFS=';' read -r _traceitem _repo file line _func uptraceid _specfp _svnrev _codefp matches _lastsvnmatch state _dummy <<< "$csvline"

        unset 'specitems[$uptraceid]'
        total_uptraces=$((total_uptraces + 1))

        # Using '%' as field separator here, for 'column' to pick up later.
        if [[ "$matches" = "Yes" && "$state" = "valid" ]]; then
            valid_uptraces=$((valid_uptraces + 1))
            valid_traced_items+=("$uptraceid")
            continue
        elif [ "$matches" = "No" ]; then
            entry="$file:$line % $uptraceid has changed % $_func"
        else
            entry="$file:$line % unknown for $uptraceid (Matches $matches State $state) % $_func"
        fi

        invalid_uptraces=$((invalid_uptraces + 1))
        # Note that this line will keep only one entry for each specid, so we may lose some.
        invalids["$uptraceid"]="$entry"
    done < <(grep "^SRC_APD_${fc}_" "$csvfile")
    echo "Read ${total_uptraces} uptraces for FC ara::${fc}."


    echo -e "\n-----------------------------------\n"
    echo "Analysis result: code uptraces view"

    echo
    echo "Found ${valid_uptraces}/${total_uptraces} valid uptraces in $csvfile"

    echo
    echo "Found ${invalid_uptraces}/${total_uptraces} invalid uptraces in $csvfile"
    printf "%s\n" "${invalids[@]}" | sort -k1,1 | column -t -s%


    echo -e "\n-------------------------------\n"
    echo "Analysis result: spec item view"

    traced_items=$((total_items - ${#specitems[@]}))
    echo
    echo "Found ${traced_items}/${total_items} specitems with uptraces"
    echo "Of those, ${#valid_traced_items[@]} are valid"
    echo "          $(( traced_items - ${#valid_traced_items[@]} )) are invalid"

    echo
    echo "Found ${#specitems[@]}/${total_items} specitems without any uptraces to them in $csvfile"
    printf "%s\n" "${!specitems[@]}" | sort | pr -T -w140 -8
}

main "$@"
