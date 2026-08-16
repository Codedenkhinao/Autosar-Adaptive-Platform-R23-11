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

usage()
{
  echo "Usage:"
  echo " Prerequisites:"
  echo " - compiled test applications"
  echo ""
  echo "$0 [-q] [-e]"
  echo " * -q disables console logging (quiet mode), logging is enabled by default"
  echo " * -e selects event-based communication test scenario, method-based by default"
}

cleanup()
{
    if [ -f $run_someip_daemon_filename ]; then
        rm $run_someip_daemon_filename
    fi
}

log_mode=""
communication_mode=""

while getopts "qe" opt; do
    case "${opt}" in
        q)
            log_mode="-q"
            ;;
        e)
            communication_mode="-e"
            ;;
        *)
            usage
            exit 1
            ;;
    esac
done

readonly wrsomeip_json_path=/tmp/wrsomeip/etc/wrsomeip/wrsomeip.json

run_someip_daemon_filename=run_someip_daemon.sh
cleanup
echo "export WRSOMEIP_CONFIG_PATH=$wrsomeip_json_path" >> $run_someip_daemon_filename
echo "/tmp/wrsomeip/bin/someipDaemon" >> $run_someip_daemon_filename
chmod 744 $run_someip_daemon_filename

gnome-terminal -e "./$run_someip_daemon_filename"

RED='\033[0;31m'
GREEN='\033[0;32m'
NO_COLOUR='\033[0m'

counter=0

readonly init_delay_ms=-100
readonly last_delay_ms=100
readonly step=2
let iters=($last_delay_ms-$init_delay_ms)/$step+1

for delay in $(eval echo "{$init_delay_ms..$last_delay_ms..$step}")
do
    let counter+=1
    ./run_test.sh -d $delay $log_mode $communication_mode
    if [ $? -eq 0 ]; then
        echo -e "*** Test iteration $counter/$iters ${GREEN}PASSED${NO_COLOUR} ***"
    else
        echo -e "*** Test iteration $counter/$iters ${RED}FAILED${NO_COLOUR} ***"
        cleanup
        exit 1
    fi
done

cleanup
exit 0
