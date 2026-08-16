#!/bin/bash -u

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

function exit_handler() {
  echo "Catching the SIGINT. Killing process...  ${BOOT_ECU1_PID}  ${BOOT_ECU2_PID}"
  sudo kill -9 ${BOOT_ECU1_PID}
  sudo kill -9 ${BOOT_ECU2_PID}

  down_network

  exit 0
}

function setup_network(){
  sudo brctl addbr br0
  sudo tunctl -t tap0
  sudo tunctl -t tap1
  sudo brctl addif br0 tap0
  sudo brctl addif br0 tap1
  sudo ip address flush dev br0
  sudo ip address add ${BRIDGE_IP} dev br0
  sudo ip link set br0 up
  sudo ip link set tap0 up
  sudo ip link set tap1 up
  sudo iptables -A FORWARD -i br0 -j ACCEPT

  ip l
}

function down_network(){
  sudo brctl delif br0 tap0
  sudo brctl delif br0 tap1
  sudo ip link set br0 down
  sudo brctl delbr br0
  sudo tunctl -d tap0
  sudo tunctl -d tap1
  sudo iptables -D FORWARD -i br0 -j ACCEPT
}

trap exit_handler SIGINT
trap

# User defined
read -p "Input your Jenkins ID:" JENKINS_USER_ID
read -sp "Input your Jenkins Password (Hidden your input):" JENKINS_USER_PASSWORD
echo ""

BRIDGE_IP='192.168.100.10/24'
ECU1_IP_ADDRESS='192.168.100.5'
ECU2_IP_ADDRESS='192.168.100.2'

# Script defined
JENKINS_URL='https://codeci.autosar.org/view/FT-ST/job/FT_ST_QEMU/lastSuccessfulBuild/artifact/build/tmp/deploy/images/qemux86'

KENERL_FILES=("bzImage-qemux86.bin")
ROOTFS_FILES=("ecu1-test-suite-image-qemux86.ext4" \
              "ecu2-test-suite-image-qemux86.ext4")

if [ "${JENKINS_USER_ID}" = "" ] || [ "${JENKINS_USER_PASSWORD}" = "" ]; then
  echo "Invalid account information for Jenkins. Please input your account."
  exit 1
fi

# Install necessary command
sudo apt install -y qemu bridge-utils uml-utilities

# Setup Network
echo '--- Setup Network ---'
setup_network

# Download artifacts
echo '--- Download artifacts ---'
for artifact in "${KENERL_FILES[@]}"
do
  if [ ! -f ${artifact} ]; then
    wget --auth-no-challenge --http-user=${JENKINS_USER_ID} --http-password=${JENKINS_USER_PASSWORD} --tries=inf ${JENKINS_URL}/${artifact}
  fi
done

for artifact in "${ROOTFS_FILES[@]}"
do
  if [ ! -f ${artifact} ]; then
    wget --auth-no-challenge --http-user=${JENKINS_USER_ID} --http-password=${JENKINS_USER_PASSWORD} --tries=inf ${JENKINS_URL}/${artifact}
  fi
done

# TODO: Find improvement point
# Necessay to update if needed
ECU1_BOOT_CMD="sudo qemu-system-i386 -device virtio-net-pci,netdev=net0,mac=52:54:00:12:34:02 -netdev tap,id=net0,ifname=tap0,script=no,downscript=no -drive file=${ROOTFS_FILES[0]},if=virtio,format=raw -vga vmware -show-cursor -usb -device usb-tablet -device virtio-rng-pci -cpu pentium2 -m 256  -kernel ${KENERL_FILES[0]} -nographic -append 'root=/dev/vda rw highres=off  mem=256M ip=192.168.7.2::192.168.7.1:255.255.255.0 vga=0 uvesafb.mode_option=640x480-32 oprofile.timer=1 uvesafb.task_timeout=-1'"

ECU2_BOOT_CMD="sudo qemu-system-i386 -device virtio-net-pci,netdev=net0,mac=52:54:00:12:34:03 -netdev tap,id=net0,ifname=tap1,script=no,downscript=no -drive file=${ROOTFS_FILES[1]},if=virtio,format=raw -vga vmware -show-cursor -usb -device usb-tablet -device virtio-rng-pci -cpu pentium2 -m 256  -kernel ${KENERL_FILES[0]} -nographic -append 'root=/dev/vda rw highres=off  mem=256M ip=192.168.7.4::192.168.7.1:255.255.255.0 vga=0 uvesafb.mode_option=640x480-32 oprofile.timer=1 uvesafb.task_timeout=-1'"

echo '--- Boot ECU1 ---'
eval "$ECU1_BOOT_CMD&"
BOOT_ECU1_PID=$!

echo '--- Boot ECU2 ---'
eval "$ECU2_BOOT_CMD&"
BOOT_ECU2_PID=$!

echo 'Run ./build-common-tests.sh to confirm connectivity between host machine and each QEMU instance'
echo '> Type Ctrl + C to quit'

wait ${BOOT_ECU1_PID} ${BOOT_ECU2_PID}

echo 'Success'
exit 0



