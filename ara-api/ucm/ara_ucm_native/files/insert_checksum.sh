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

unset FOLDER ALGO EXCLUDE MANIFEST

if [ ! -z ${botan_prefix+x} ]; then
  echo "botan prefix is set"
  export PATH=$PATH:${botan_prefix}/bin
  if [ -z ${LD_LIBRARY_PATH+x} ]; then
    export LD_LIBRARY_PATH=${botan_prefix}/lib
  else
    export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:${botan_prefix}/lib
  fi
fi

usage()
{
  echo "Usage: $(basename "$0") [ -a algorithm ]
                        [ -f folder ] 
                        [ -e exclude ]
                        [ -m manifest ]"
  echo "  Supported algos e.g. CRC32, SHA-256"
  echo "  Exclude can be defined multiple times"
  exit 2
}

while getopts 'a:e:f:m:?h' c
do
  case $c in
    a) ALGO=$OPTARG ;;
    f) ZIPFOLDER=$OPTARG ;;
    e) EXCLUDE="-not -name $OPTARG $EXCLUDE" ;;
    m) SWPKG_MANIFEST=$OPTARG ;;
    h|?) echo "Usage: $(basename "$0") -f folder -m manifest -a algo -e exclude" ;; esac
done

if [ -z ${ZIPFOLDER+x} ]
then
  echo "No folder defined"
  usage
fi

if [ -z ${ALGO+x} ]
then
  echo "No algorithm defined"
  usage
fi

if [ -z ${SWPKG_MANIFEST+x} ]
then
  echo "No manifest defined"
  usage
fi

if ! [ -f $SWPKG_MANIFEST ]
then
    echo "{}" > $ZIPFOLDER/$SWPKG_MANIFEST
fi

# exclude the manifest itself
EXCLUDE="-not -name $SWPKG_MANIFEST $EXCLUDE"

cd "$ZIPFOLDER"

jq 'del(.files)' "$SWPKG_MANIFEST" > temp.json && mv temp.json "$SWPKG_MANIFEST"

#list files in folder
for folder in $(find . -type d -a -not -name . -printf '%P\n') ; do
    echo "Handling $folder"
    for file in $(find "$folder" -type l) ; do
        echo "Handling link $file"
        KEY="[\"files\",\"$(echo "$file" | sed 's:/:\",\":g')\"]"
        CRC=$(botan hash --algo=$ALGO --no-fsname --format=hex $file)
        jq --argjson KEY $KEY --arg CRC $CRC 'setpath($KEY; $CRC)' "$SWPKG_MANIFEST" > temp.json && mv temp.json "$SWPKG_MANIFEST"
    done

    for file in $(find "$folder" -type f) ; do
        echo "Handling file $file"
        KEY="[\"files\",\"$(echo "$file" | sed 's:/:\",\":g')\"]"
        CRC=$(botan hash --algo=$ALGO --no-fsname --format=hex $file)
        jq --argjson KEY $KEY --arg CRC $CRC 'setpath($KEY; $CRC)' "$SWPKG_MANIFEST" > temp.json && mv temp.json "$SWPKG_MANIFEST"
    done
done

#list files except SWPKG_MANIFEST.json 
for file in $(find . -maxdepth 1 -type f $EXCLUDE -printf '%P\n'); do
    echo "Handling file $file"
    KEY="[\"files\",\"$(echo "$file" | sed 's:/:\",\":g')\"]"
    CRC=$(botan hash --algo=$ALGO --no-fsname --format=hex $file)
    jq --argjson KEY $KEY --arg CRC $CRC 'setpath($KEY; $CRC)' "$SWPKG_MANIFEST" > temp.json && mv temp.json "$SWPKG_MANIFEST"
done

for file in $(find . -maxdepth 1 -type l $EXCLUDE -printf '%P\n'); do
    echo "Handling link $file"
    KEY="[\"files\",\"$(echo "$file" | sed 's:/:\",\":g')\"]"
    CRC=$(botan hash --algo=$ALGO --no-fsname --format=hex $file)
    jq --argjson KEY $KEY --arg CRC $CRC 'setpath($KEY; $CRC)' "$SWPKG_MANIFEST" > temp.json && mv temp.json "$SWPKG_MANIFEST"
done

echo "$0 done"
