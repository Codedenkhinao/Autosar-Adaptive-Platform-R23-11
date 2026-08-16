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

import multiprocessing
import os
import time
import getpass
import pexpect
import re
import signal
#import psutil


class TimeoutError(Exception):
    pass


def _sig_alarm(sig, tb):
    raise TimeoutError("timeout")


class QemuWrapper(multiprocessing.Process):
    '''
    TODO
    '''

    def __init__(self, suPasswd, inst, queueR, queueT, APD_IMAGE, RUNQEMU_OPT):
        multiprocessing.Process.__init__(self)

        self.ips = None
        self.queueR = queueR
        self.queueT = queueT
        # disable output redirection to parse terminal output
        self._qemuCmd = "runqemu qemux86 bootparams=\"REDIRECT_TERMINAL=false\" " + APD_IMAGE + " " + RUNQEMU_OPT
        self._qemuParams = "-net socket,mcast=224.244.224.245:30491"
        self._suPasswd = suPasswd
        self._xpipePath = "/tmp/xterm_pipe_%d" % inst
        self.regex = re.compile("(?:(?i)([\\W\\w\\s]{0,})(ipaddr=)([\\d\\.]{0,}))")
        if not os.path.exists(self._xpipePath):
            os.mkfifo(self._xpipePath)


#    def _is_process_running(self, name):
#        for process in psutil.process_iter(['name']):
#            if process.name().__contains__(name):
#                return True
#        return False

#    def _is_qemu_running(self):
#        if self._is_process_running("qemu-system"):
#            return True
#        return False

    def _get_ip(self, qemucommand):
        matchArray = self.regex.match(qemucommand)
        if matchArray:
            # IP, TAP, SM
            return matchArray.group(3)

    def configure_instance(self, xmlCfg=None):
        pass

    def run(self):
        _timeout = 120
        _IP_Config_found = False
        signal.signal(signal.SIGALRM, _sig_alarm)

        my_env = os.environ.copy()
        my_env["OE_TMPDIR"] = my_env["BUILDDIR"] + "/tmp"
        my_env[
            "DEPLOY_DIR_IMAGE"] = my_env["BUILDDIR"] + "/tmp/deploy/images/qemux86"

        _FREERUN_COMPONENTS = self.queueR.get()
        _FREERUN_PATTERN = self.queueR.get()

        # using pexpect to workaround no tty issue in popen
        self._child = pexpect.spawn("/bin/bash")
        self._child.sendline("export PATH=%s" % my_env["PATH"])
        self._child.sendline("export OE_TMPDIR=%s" % my_env["OE_TMPDIR"])
        self._child.sendline(
            "export DEPLOY_DIR_IMAGE=%s" % my_env["DEPLOY_DIR_IMAGE"])
        self._child.sendline('%s qemuparams="%s ">%s' %(self._qemuCmd, self._qemuParams,self._xpipePath))

        self._xpipe = open(self._xpipePath, "r")
        self._child.sendline(self._suPasswd)

        # Block until QEMU is running
#        while not self._is_qemu_running():
#            pass

        try:
            signal.alarm(_timeout)
            ln = self._xpipe.readline()
            while ln:
                print(ln)
                for _com, _sucess in _FREERUN_COMPONENTS.items():
                    if not _sucess:
                        _com_pass = True
                        for _i, _pattern in enumerate(_FREERUN_PATTERN[_com]):
                            if not _pattern[0]:
                                _com_pass = False
                                if _pattern[1] in ln:
                                    _FREERUN_PATTERN[_com][_i][0] = True
                        if _com_pass:
                            _FREERUN_COMPONENTS[_com] = True

                if _IP_Config_found:
                    self.ips = self._get_ip(ln)
                    _IP_Config_found = False
                if "IP-Config: Complete" in ln:
                    _IP_Config_found = True
                if "Running network initialization script." in ln:
                    signal.alarm(0)
                    break
                ln = self._xpipe.readline()
        except TimeoutError:
            print("ITM::INIT_TIMEOUT")
            self.ips = None

        self._xpipe.close()
        self.queueT.put(_FREERUN_COMPONENTS)
        self.queueT.put(_FREERUN_PATTERN)
        self.queueT.put(self.ips)
        self.queueT.put(self._xpipePath)

        del _FREERUN_COMPONENTS
        del _FREERUN_PATTERN

        o = self.queueR.get()

        if o == "killQemuNormal":
            self.queueT.put("killQemuGrc")
        elif o == "killQemuTO":
            self.queueT.put("killQemuFrc")

        self._child.close(True)
        while self._child.isalive():
            time.sleep(1)


if __name__ == "__main__":
    suPasswd = getpass.getpass("sudo password: ")
    q0 = QemuWrapper(suPasswd, 0)
    q1 = QemuWrapper(suPasswd, 1)
    q0.configure_instance()
    q1.configure_instance()
    q0.start()
    q1.start()
    q0.join()
    q1.join()
