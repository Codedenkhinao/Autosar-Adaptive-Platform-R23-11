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

echo "Installing updates to Executables Handler update test config started."

# simulate remove application
rm -r config-executables-handler-test-update/opt/ProcessInCustomFG

# simulate newly installed application
mv config-executables-handler-test-update/var/NewlyInstalledAppInCustomFG/ config-executables-handler-test-update/opt/NewlyInstalledAppInCustomFG

# simulate an updated application
rm config-executables-handler-test-update/var/AdditionalApplication/etc/MANIFEST.json
cp config-executables-handler-test-update/var/ExecutionManifests/AdditionalApplicationUpdatedManifest.json config-executables-handler-test-update/var/AdditionalApplication/etc/MANIFEST.json

# MovableApp is moved to a renamed directory, but its name is kept.
mv config-executables-handler-test-update/opt/MovableApp config-executables-handler-test-update/opt/MovableUpdatedApp

echo "Installing updates to Executables Handler update test config finished."
