#!/bin/sh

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

# This shell script can be used to run the (by default, ara::com) unit tests.
# It expects that core-image-apd-devel is built in the default location.
utbinary=/usr/share/tests/gtest_com_unit_test
# utbinary=/usr/sbin/ara-unit-test-runner
TEST_IMAGE_ROOTFS=core-image-apd-devel-qemux86.tar.bz2
IMAGE_PATH_IN_POKY=build/tmp/deploy/images/qemux86/${TEST_IMAGE_ROOTFS}
cd ../../../poky
if [ ! -f ${IMAGE_PATH_IN_POKY} ]
then
        echo "Please build ${TEST_IMAGE_ROOTFS} first."
        exit 42
fi
rm -rf images && mkdir images
cp ${IMAGE_PATH_IN_POKY} images
rm -rf out && mkdir out

docker import ${IMAGE_PATH_IN_POKY} ara-apd:latest
# run the tests and ignore the exit code, so that the docker rmi below always runs
docker run --rm -v `pwd`/out:/out ara-apd:latest ${utbinary} --gtest_output=xml:/out/
docker rmi ara-apd:latest
