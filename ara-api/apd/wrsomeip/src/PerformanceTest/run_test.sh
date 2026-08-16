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
shopt -s nullglob


readonly RED='\033[0;31m'
readonly GREEN='\033[0;32m'
readonly NO_COLOUR='\033[0m'

usage()
{
    echo "Usage:"
    echo " Prerequisites:"
    echo " - running someipDaemon"
    echo " - compiled test applications"
    echo ""
    echo "$0 [-d <delay>] [-q] [-e]"
    echo " * -d sets <delay> in msecs, when positive: server starts after client, otherwise client starts after server, zero by default"
    echo " * -q disables console logging (quiet mode), logging is enabled by default"
    echo " * -e selects event-based communication test scenario, method-based by default"
}

verifyIteration()
{
    local status=$1
    local delay=$2
    if [ $status -eq 0 ] ; then
        echo -e "*** Test with delay $delay msec completed with ${GREEN}OK${NO_COLOUR} status ***"
        exit 0
    else
        echo -e "*** Test with delay $delay msec completed with ${RED}FAILURE${NO_COLOUR} status ***"
        exit 1
    fi
}

cleanup()
{
    rm "$run_server_filename"
}

main()
{
    local delay=0
    local log_mode=ON
    local communication_mode=METHOD

    while getopts "d:qe" opt; do
        case "${opt}" in
            d)
                delay=${OPTARG}
                ;;
            q)
                log_mode=OFF
                ;;
            e)
                communication_mode=EVENT
                ;;
            *)
                usage
                exit 1
                ;;
        esac
    done

    local is_number='^[-]?[0-9]+$'
    if ! [[ $delay =~ $is_number ]] ; then
        usage
        exit 1
    fi

    readonly DIR="${DIR:-"/tmp/wrsomeip"}"

    readonly wrsomeip_json_path="$DIR/etc/wrsomeip/wrsomeip.json"

    export WRSOMEIP_APP_NAME=client
    export WRSOMEIP_CONFIG_PATH=$wrsomeip_json_path

    local run_server_filename="run_server.sh"
    echo '#!/bin/bash' > "$run_server_filename"
    echo "export WRSOMEIP_APP_NAME=server" >> "$run_server_filename"
    echo "export WRSOMEIP_CONFIG_PATH=$wrsomeip_json_path" >> "$run_server_filename"
    chmod 744 "$run_server_filename"

    if [ "$log_mode" == "OFF" ] ; then
        log_mode_arg="-q"
    else
        log_mode_arg=""
    fi

    if [ "$communication_mode" == "METHOD" ]; then
        ClientAppExec="$DIR/bin/MethodClient"
        ServerAppExec="$DIR/bin/MethodServer"
    else
        ClientAppExec="$DIR/bin/EventClient"
        ServerAppExec="$DIR/bin/EventServer"
    fi

    if [ $delay -lt 0 ] ; then
        echo "$ServerAppExec $log_mode_arg" >> "$run_server_filename"
        gnome-terminal -e "./$run_server_filename"
        local abs_delay=${delay#-}
        echo "Client will start after $abs_delay msecs..."
        "$ClientAppExec" -d "$abs_delay" "$log_mode_arg"
    else
        echo "echo \"Server will start after $delay msecs...\"" >> "$run_server_filename"
        echo "$ServerAppExec -d $delay $log_mode_arg" >> "$run_server_filename"
        echo 'echo Finished with $?' >> "$run_server_filename"
        echo "sleep 3" >> "$run_server_filename"
        gnome-terminal -e "./$run_server_filename"
        "$ClientAppExec" "$log_mode_arg"
    fi

    local exit_status=$?
    cleanup
    verifyIteration $exit_status $delay
}

main "$@"
