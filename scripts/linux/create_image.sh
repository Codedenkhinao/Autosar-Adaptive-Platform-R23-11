#!/bin/bash

echo "INFO  ############  STARTING SCRIPT create_image.sh  ############"

# create docker image using Dockerfile
echo "INFO	creating docker image ubuntu_for_apd_r23 ..."
docker build -f ./internal/Dockerfile -t ubuntu_for_apd_r23 .

echo "INFO  ############  FINISH  ############"
