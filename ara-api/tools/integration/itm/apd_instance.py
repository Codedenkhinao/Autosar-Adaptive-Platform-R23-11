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

import qemu_wrapper
import pexpect
import getpass
import time
import multiprocessing
import queue
from threading import Timer
import os
import json
from pprint import pprint


class ApdInstance():
    '''
    '''

    def __init__(self,
                 inst,
                 suPasswd,
                 _FREERUN,
                 _CISERVER,
                 _APD_IMAGE,
                 _RUNQEMU_OPT,
                 _SSH_TO=3,
                 _FREERUN_TO=10,
                 jsonFile=None):
        self._SSH_TO = _SSH_TO
        self._FREERUN_TO = _FREERUN_TO
        self._FREERUN = _FREERUN
        self._CISERVER = _CISERVER
        self._final_result = 1

        self._load_cfg(jsonFile)

        self.queueR = multiprocessing.Queue()
        self.queueT = multiprocessing.Queue()
        self._qemu = qemu_wrapper.QemuWrapper(
            suPasswd,
            inst,
            queueR=self.queueT,
            queueT=self.queueR,
            APD_IMAGE=_APD_IMAGE,
            RUNQEMU_OPT=_RUNQEMU_OPT)

    def _create_ssh(self):
        ssh_newkey = 'Are you sure you want to continue connecting'
        ssh_noRoute_error_message = 'No route to host'
        # remove interactive ssh for simplicity
        # parameterized .. stop at 1st error and threshold
        self.apdSSH = pexpect.spawn("ssh root@%s /bin/sh -i" % self.ips)
        ssh_cmd_expected_index = self.apdSSH.expect(["# ", pexpect.TIMEOUT, ssh_newkey, ssh_noRoute_error_message, pexpect.EOF])
        if ssh_cmd_expected_index == 1:
            print("ITM: SSH Timeout: %s" % self.ips)
            print(self.apdSSH.before)
            self.queueT.put("killQemuTO")
            self.queueR.get()
            sys.exit(2)
        if ssh_cmd_expected_index == 2:
            self.apdSSH.sendline('yes')
            ssh_accept_expected_index = self.apdSSH.expect(["# ", pexpect.TIMEOUT, pexpect.EOF])
            if ssh_accept_expected_index == 1:
                print("ITM: SSH Timeout while adding to known hosts: %s" % self.ips)
                print(self.apdSSH.before)
                self.queueT.put("killQemuTO")
                self.queueR.get()
                sys.exit(2)
            if ssh_accept_expected_index == 2:
                print("ITM: Did not receive expected output while adding to known hosts: %s" % self.ips)
                print(self.apdSSH.before)
                self.queueT.put("killQemuTO")
                self.queueR.get()
                sys.exit(2)
        if ssh_cmd_expected_index == 3:
            print("ITM: Could not connect to host: %s" % self.ips)
            print(self.apdSSH.before)
            self.queueT.put("killQemuTO")
            self.queueR.get()
            sys.exit(2)
        if ssh_cmd_expected_index == 4:
            print("ITM: Did not receive expected output while trying to connect to host: %s" % self.ips)
            print(self.apdSSH.before)
            self.queueT.put("killQemuTO")
            self.queueR.get()
            sys.exit(2)

        print(self.apdSSH.before)

    def configure(self):
        self._qemu.configure_instance()

    def run(self):
        self._qemu.start()
        self.queueT.put(self._FREERUN_COMPONENTS)
        self.queueT.put(self._FREERUN_PATTERN)

        self._FREERUN_COMPONENTS = self.queueR.get()
        self._FREERUN_PATTERN = self.queueR.get()
        self.ips = self.queueR.get()
        self.xpipe = open(self.queueR.get(), "r")

        if self.ips is None:
            self._timeoutPanic()
            print("ITM::FAIL (Could not get IP)")
            self._final_result = 1
            return

        print(self.ips)

        # Sleep for few seconds to allow dropbear to setup SSH
        # Disabled due to workaround of issue TFAPD-5613. Must be enabled when
        # proper fix is emplaced
        #time.sleep(self._SSH_TO)

        #self._create_ssh()

        # Run testcases
        self._run_test()

    def _run_test(self):
        # this should be a container to run test cases and gather final result
        o = True

        if self._FREERUN:
            o = self._tc0(self._FREERUN_TO)
        else:
            o = self._run_integration_tc()

        if not o:
            print("ITM::FAIL")
            self._final_result = 1
        else:
            print("ITM::PASS")
            self._final_result = 0

    def _tc0(self, timeout=10):
        '''
        image functionality test
        '''
        diag = False
        emo = False

        t = Timer(timeout, self._timeoutPanic)
        t.start()

        ln = self.xpipe.readline()
        while True:
            try:
                o = self.queueR.get(False)
                if o == "killQemuFrc":
                    return False
            except queue.Empty:
                pass

            print(ln)
            _freerun_pass = True
            for _com, _sucess in self._FREERUN_COMPONENTS.items():
                if not _sucess:
                    _freerun_pass = False
                    _com_pass = True
                    for _i, _pattern in enumerate(self._FREERUN_PATTERN[_com]):
                        if not _pattern[0]:
                            _com_pass = False
                            if _pattern[1] in ln:
                                self._FREERUN_PATTERN[_com][_i][0] = True
                    if _com_pass:
                        self._FREERUN_COMPONENTS[_com] = True
            if _freerun_pass:
                break

            ln = self.xpipe.readline()
        # Cancelling the timer event to avoid triggering while waiting for qemu_wrapper to respond
        # The test has been already done so no timeout should be triggered at this point
        t.cancel()
        self.queueT.put("killQemuNormal")
        o = self.queueR.get()
        if o == "killQemuGrc":
            return True
        else:
            return False

    def _run_integration_tc(self):
        '''
        image functionality test
        '''
        _verdict = True

        # caveat: Timeout uses the sum of TO values of all TC entries
        t = Timer(self._INTEGRATION_TC_TO, self._timeoutPanic)
        t.start()

        while True:
            ln = self.xpipe.readline()
            print(ln.strip())
            _all_done = True
            for _i, (_done, _tc_name) in enumerate(self._INTEGRATION_TC):
                if not _done:
                    _all_done = False
                    if "INTEGRATION TEST <%s> {SUCCESS}" % _tc_name in ln:
                        self._INTEGRATION_TC[_i][0] = True
                    if "INTEGRATION TEST <%s> {FAIL}" % _tc_name in ln:
                        self._INTEGRATION_TC[_i][0] = True
                        _verdict = False
            if _all_done:
                # Cancelling the timer event to avoid triggering while waiting for qemu_wrapper to respond
                # The test has been already done so no timeout should be triggered at this point
                t.cancel()
                self.queueT.put("killQemuNormal")
                o = self.queueR.get()
                if o == "killQemuGrc":
                    return _verdict
                else:
                    return False
            try:
                o = self.queueR.get(False)
                if o == "killQemuFrc":
                    return False
            except queue.Empty:
                pass

    def terminate(self):
        self._qemu.join()
        return self._final_result

    def _timeoutPanic(self):
        self.queueT.put("killQemuTO")
        print("ITM::<<Test timeout>>")
        if self._FREERUN:
            print("FREERUN_COMPONENTS: ")
            pprint(self._FREERUN_COMPONENTS)
            print()
            print("FREERUN_PATTERN: ")
            pprint(self._FREERUN_PATTERN)
        else:
            print("INTEGRATION TC STATUS: ")
            pprint(self._INTEGRATION_TC)

    def _load_cfg(self, json_file_to_open):
        json_obj = json.loads(open(json_file_to_open, "r").read())

        if self._FREERUN:
            try:
                self._FREERUN_COMPONENTS = {
                    str(comp): False
                    for comp in list(json_obj["FREERUN_PATTERN"].keys())
                }
                self._FREERUN_PATTERN = {
                    str(_com): [[False, str(pattern)] for pattern in patterns]
                    for _com, patterns in list(json_obj["FREERUN_PATTERN"]
                                               .items())
                }
            except KeyError:
                self._FREERUN_COMPONENTS = {}
                self._FREERUN_PATTERN = {}
        else:
            self._FREERUN_COMPONENTS = {}
            self._FREERUN_PATTERN = {}
            try:
                self._INTEGRATION_TC = [[False, str(x[0])]
                                        for x in json_obj["INTEGRATION_TEST"]]
                self._INTEGRATION_TC_TO = sum(
                    [x[1] for x in json_obj["INTEGRATION_TEST"]])
            except KeyError:
                self._INTEGRATION_TC = []
                self._INTEGRATION_TC_TO = 0


if __name__ == "__main__":
    import argparse
    import subprocess
    import sys

    _jsonDir = os.path.abspath(os.path.split(sys.argv[0])[0])
    _json_default_file = "/".join([_jsonDir, "itm_freerun_testcases.json"])

    parser = argparse.ArgumentParser(
        description=
        'The Integration Testing Framework (ITM) for configuring, executing, and validating integration test-cases for the APD.'
    )
    parser.add_argument(
        '--ci',
        action="store_true",
        help="Is the ITM running on the CI server?")
    parser.add_argument(
        '--freerun',
        action="store_true",
        help="Is the ITM running in free-run mode?")
    parser.add_argument(
        '--image',
        action="store",
        dest="APD_IMAGE",
        default="core-image-apd-devel",
        help="The image name that the ITM should run")
    parser.add_argument(
        '--qemuopts',
        action="store",
        dest="RUNQEMU_OPT",
        default="nographic",
        help="The additional options to be passed to QEMU")
    parser.add_argument(
        '--sshtimeout',
        action="store",
        dest="SSH_TO",
        type=int,
        default=3,
        help="The time to wait until the SSH link is ready")
    parser.add_argument(
        '--freeruntimeout',
        action="store",
        dest="FREERUN_TO",
        type=int,
        default=10,
        help="The runtime of free-run test")
    parser.add_argument(
        '--jsonfile',
        action="store",
        dest="JSON_FILE",
        default=_json_default_file,
        help="The JSON file containing the test patterns")
    _args = parser.parse_args()

    APD_FREERUN = _args.freerun
    APD_CISERVER = _args.ci
    APD_IMAGE = _args.APD_IMAGE
    RUNQEMU_OPT = _args.RUNQEMU_OPT
    SSH_TO = _args.SSH_TO
    FREERUN_TO = _args.FREERUN_TO
    JSON_FILE = _args.JSON_FILE

    suPasswd = ""

    _ifaces = subprocess.check_output(
        "ifconfig | sed -e 's/\s.*$//'", shell=True,
        universal_newlines=True).split()

    if APD_CISERVER:
        if not any("tap" in s for s in _ifaces):
            print("No pre-configured TAP devices found.")
            print("Aborting")
            sys.exit(2)
    else:
        if not any("tap" in s for s in _ifaces):
            print("No pre-configured TAP devices found.")
            suPasswd = getpass.getpass(
                "sudo password (for creating TAP devices: ")

    if APD_FREERUN:
        print("Running in FREE-RUN mode", end=' ')
    else:
        print("Running in INTEGRATION-TEST mode", end=' ')
    if APD_CISERVER:
        print("on CI server", end=' ')
    else:
        print("outside CI server", end=' ')
    print(
        "using the parameters: APD_IMAGE=%s - RUNQEMU_OPT=%s - SSH_TO=%d - FREERUN_TO=%d - JSON_FILE=%s"
        % (APD_IMAGE, RUNQEMU_OPT, SSH_TO, FREERUN_TO, JSON_FILE))

    apd0 = ApdInstance(0, suPasswd, APD_FREERUN, APD_CISERVER, APD_IMAGE,
                       RUNQEMU_OPT, SSH_TO, FREERUN_TO, JSON_FILE)

    apd0.configure()
    apd0.run()
    sys.exit(apd0.terminate())
