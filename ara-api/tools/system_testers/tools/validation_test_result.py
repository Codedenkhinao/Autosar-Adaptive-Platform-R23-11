#!/usr/bin/env python3
# vim: set expandtab ts=2:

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

import xml.etree.ElementTree as ET
import sys
import os
import argparse


class SystemTestResultValidator():

    def __init__(self):
        self.failed_case = []
        self.expected_failed_case = []

    def parse(self, xml_path):
        self.tree = ET.parse(xml_path)
        self.root = self.tree.getroot()
        return self.root

    def parse_expected_failed_case(self, expected_failed_case):
        self.expected_failed_case = expected_failed_case.split(',')

    def parse_failed_case(self):
        # List up failed test case within expected fail case
        for e in self.root.findall(".//testcase"):
            for child in list(e):
                if child.tag == "failure":
                    self.failed_case.append(e.get("name"))

    '''
    Compare with failed case and 'expected' failed case
    '''
    def negative_validation(self, expected_failed_case):
        diff_list = list(set(self.failed_case) - set(expected_failed_case))
        if len(diff_list) != 0:
            return False, diff_list
        else:
            return True, None

    def positive_validation(self, expected_failed_case):
        diff_list = list(set(expected_failed_case) - set(self.failed_case))
        if len(diff_list) != 0:
            return True, diff_list
        else:
            return False, None

    def __del__(self):
        pass


if __name__ == "__main__":

    parser = argparse.ArgumentParser(description='This program is validator for WG-AP-ST')
    parser.add_argument('-l', '--list', default='None')
    args = parser.parse_args()

    checker = SystemTestResultValidator()

    checker.parse(os.getcwd() + "/../build/result.xml")

    checker.parse_failed_case()
    checker.parse_expected_failed_case(args.list)

    result, diff_list = checker.positive_validation(checker.expected_failed_case)
    if result is True:
        print("Some feature of ara-api may be implemented. You could remove the item from 'expected fail test cases'")
        for item in diff_list:
            print('=> {}'.format(item))
        print('')

    result, diff_list = checker.negative_validation(checker.expected_failed_case)

    if result is False:
        print("There are FAIL test cases except expcted FAIL.")
        for item in diff_list:
            print('=> {}'.format(item))

        # Report as Fail
        sys.exit(1)
    else:
        print("There are NOT FAIL test cases except expcted FAIL.")
        # Report as Pass
        sys.exit(0)
