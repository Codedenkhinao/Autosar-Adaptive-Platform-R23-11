#!/usr/bin/env python3
# --------------------------------------------------------------------------
# |              _    _ _______     .----.      _____         _____        |
# |         /\  | |  | |__   __|  .  ____ .    / ____|  /\   |  __ \       |
# |        /  \ | |  | |  | |    .  / __ \ .  | (___   /  \  | |__) |      |
# |       / /\ \| |  | |  | |   .  / / / / v   \___ \ / /\ \ |  _  /       |
# |      / /__\ \ |__| |  | |   . / /_/ /  .   ____) / /__\ \| | \ \       |
# |     /________\____/   |_|   ^ \____/  .   |_____/________\_|  \_\      |
# |                              . _ _  .                                  |
# --------------------------------------------------------------------------
#
# All Rights Reserved.
# Any use of this source code is subject to a license agreement with the
# AUTOSAR development cooperation.
# More information is available at www.autosar.org.
#
# Disclaimer
#
# This work (specification and/or software implementation) and the material
# contained in it, as released by AUTOSAR, is for the purpose of information
# only. AUTOSAR and the companies that have contributed to it shall not be
# liable for any use of the work.
#
# The material contained in this work is protected by copyright and other
# types of intellectual property rights. The commercial exploitation of the
# material contained in this work requires a license to such intellectual
# property rights.
#
# This work may be utilized or reproduced without any modification, in any
# form or by any means, for informational purposes only. For any other
# purpose, no part of the work may be utilized or reproduced, in any form
# or by any means, without permission in writing from the publisher.
#
# The work has been developed for automotive applications only. It has
# neither been developed, nor tested for non-automotive applications.
#
# The word AUTOSAR and the AUTOSAR logo are registered trademarks.
# --------------------------------------------------------------------------

import argparse
import struct
import os
import gzip
import io
import sys
import xml.etree.ElementTree as ET
import hashlib
from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.backends import default_backend
import base64

autosar_namespace = {'autosar': 'http://autosar.org/schema/r4.0'}

def sign_data(file_path, private_key_path):

    with open(private_key_path, 'rb') as key_file:
        private_key = serialization.load_pem_private_key(
            key_file.read(),
            password=None,
            backend=default_backend()
        )

    with open(file_path, "rb") as f:
        data = f.read()

    data_hash = hashlib.sha256(data).digest()

    signature = private_key.sign(data_hash)
    signature_b64 = base64.b64encode(signature).decode('utf-8')

    return signature_b64

def align_to_4_bytes(data):
    """
    Aligns the given data to 4-byte boundaries by adding padding if necessary.

    Args:
        data (bytes): The data to be aligned.

    Returns:
        bytes: The aligned data.
    """
    remaining_bytes = len(data) % 4
    if remaining_bytes > 0:
        padding_bytes = 4 - remaining_bytes
        data += b'\x00' * padding_bytes
    return data


class VehiclePackage:
    """
    Represents a vehicle package and provides methods for appending certificates,
    compressing data, adding authentication, and packing the data.

    Attributes:
        magic_string (bytes): The magic string identifier for the vehicle package.
        major_version (int): The major version number.
        minor_version (int): The minor version number.
        no_certificates (int): The number of certificate files.
        certificate_files (list): A list of paths to certificate files.
        input_arxml (str): The path to the input ARXML file.
        output_file (str): The name of the output file.
        private_key (str): The private key for authentication.
        packed_data (bytes): The packed data.
        file (file object): The file object for writing the vehicle package.

    Methods:
        append_certificates: Appends the certificates to the vehicle package.
        append_deflate_data: Appends the compressed data to the vehicle package.
        append_authentication: Appends the authentication tag to the vehicle package.
        pack: Packs the vehicle package.
    """
    def __init__(self, input_arxml, certificate_files, private_key, output_arvp, major_version = 1, minor_version = 0):
        """
        Initializes a VehiclePackage object.

        Args:
            major_version (int): The major version number.
            minor_version (int): The minor version number.
            certificate_files (list): A list of paths to certificate files.
            input_arxml (str): The path to the input ARXML file.
            private_key (str): The private key for authentication.
            output_arvp (str): The path to the output ARVP file
        """
        self.magic_string = "ARVP".encode()
        self.major_version = major_version
        self.minor_version = minor_version
        self.no_certificates = len(certificate_files)
        self.certificate_files = certificate_files
        self.input_arxml = input_arxml
        file_no_extension = os.path.splitext(os.path.basename(input_arxml))[0]
        self.output_file = os.path.join(output_arvp, file_no_extension + '.arvp')
        self.private_key = private_key
        self.packed_data = None
        self.file = None

    def calculate_swpkg_size(self):
        """
        Calucate size of software package and overwrite to arxml
        """
        my_swpm_tree = ET.parse(self.input_arxml)
        autosar_tag = my_swpm_tree.getroot()
        software_packages = autosar_tag.findall(".//autosar:SOFTWARE-PACKAGE", autosar_namespace)
        if not len(software_packages):
            raise TypeError("Not found SOFTWARE-PACKAGE")

        for software_package in software_packages:
            app_name_tag = software_package.find('./autosar:SHORT-NAME', autosar_namespace)
            if app_name_tag is not None:
                app_name = app_name_tag.text
                zip_app_dir = os.path.join(os.path.dirname(self.input_arxml), f'{app_name}.zip')
                if not os.path.isfile(zip_app_dir):
                    raise TypeError("Not found {}".format(zip_app_dir))
                swpkg_size = str(os.path.getsize(zip_app_dir))
                compressed_size_tag = software_package.find("./autosar:COMPRESSED-SOFTWARE-PACKAGE-SIZE", autosar_namespace)
                compressed_size_tag.text = swpkg_size
        

        ET.register_namespace('', autosar_namespace["autosar"])
        my_swpm_tree.write(self.input_arxml, encoding="UTF-8", xml_declaration=True)       

    def append_certificates(self):
        """
        Appends the certificates to the vehicle package.
        """
        self.file = open(self.output_file, "ab")
        self.file.truncate(0)
        self.packed_data += struct.pack('<H', len(self.certificate_files))
        for cert_file in self.certificate_files:
            with open(cert_file, 'rb') as input_file:
                file_content = input_file.read()
                file_size = len(file_content)
                aligned_file_content = align_to_4_bytes(file_content)
                self.packed_data += struct.pack('I', file_size)
                self.packed_data += aligned_file_content

    def append_deflate_data(self):
        """
        Appends the compressed data to the vehicle package.
        """
        buffer_io = io.BytesIO()
        with open(self.input_arxml, "rb") as input_file:
            content = input_file.read()
            with gzip.GzipFile(fileobj=buffer_io, mode='wb', compresslevel=9, mtime=0.) as gz:
                gz.write(content)

        compressed_data = buffer_io.getvalue()
        compressed_size = len(compressed_data)
        aligned_compressed_data = align_to_4_bytes(compressed_data)

        uncompressed_size = os.path.getsize(self.input_arxml)

        self.packed_data += struct.pack('I', uncompressed_size)
        self.packed_data += struct.pack('I', compressed_size)
        self.packed_data += aligned_compressed_data

    def append_authentication(self):
        """
        Appends the authentication tag to the vehicle package.
        """
        self.file.write(self.packed_data)
        self.file.flush()

        auth_tag = sign_data(self.output_file, self.private_key).encode().strip()


        self.packed_data = struct.pack('I', len(auth_tag))
        aligned_auth_tag = align_to_4_bytes(auth_tag)
        self.packed_data += aligned_auth_tag

    def pack(self):
        """
        Packs the vehicle package.
        """
        self.packed_data = struct.pack(
            "<4sBB", self.magic_string, self.major_version, self.minor_version)
        self.append_certificates()
        self.append_deflate_data()
        self.append_authentication()
        self.file.write(self.packed_data)
        self.file.close()
        print(self.output_file,"Generated successfully")