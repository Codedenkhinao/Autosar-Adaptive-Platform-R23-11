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

if ! [[ "$PWD" =~ .*\/ucm\/pkgmgr\/src\/test\/data\/swpackages ]]; then
  echo "This script should be executed in swpackages directory"
  exit
fi
declare -A PKGS
PKGS[install,name]="SWP_TEST1_INS.zip"
PKGS[install,dir]="install"
PKGS[remove,name]="SWP_TEST1_REM.zip"
PKGS[remove,dir]="remove"
PKGS[update,name]="SWP_TEST1_UPD.zip"
PKGS[update,dir]="update"
PKGS[removebase,name]="SWP_BASE_REM.zip"
PKGS[removebase,dir]="SWCL_BASE_remove"
for type in install remove update removebase; do
  # delete previous archive
  rm -v ${PKGS[$type,name]}
  # recreate archive
  cd ${PKGS[$type,dir]}
  zip -r ../${PKGS[$type,name]} \
  SWPKG_MANIFEST.json \
  SWCL_MANIFEST.json \
  *
  cd ..
done
