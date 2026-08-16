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

"""
Machine class.
"""

from ..utils.container import Container


class Machine(object):
    """Machine"""
    def __init__(self, fqn, configuration, phm_config=None, tsync_config=None):
        self._processes = Container()
        self.ip_address = "127.0.0.1"
        self.network_mask = "255.255.255.255"
        self.gateway = "127.0.0.0"
        self.sd_address = ""
        self.sd_port = ""
        self._fqn = fqn
        self._configuration = configuration
        self._phm_config = phm_config
        self._tsync_config = tsync_config

    def __str__(self):
        return "Machine(%s)->Processes(%s)" % (self.name, self._processes)

    def __repr__(self):
        return self.__str__()

    def add_process(self, process):
        """Appends a process to the set of processes on the machine"""
        self._processes.add(process)

    @property
    def processes(self):
        """Getter"""
        return self._processes

    @property
    def name(self):
        return self._fqn.split("/")[-1]

    @property
    def fqn(self):
        return self._fqn

    @property
    def configuration(self):
        return self._configuration

    @property
    def phm_config(self):
        return self._phm_config
    
    @property
    def tsync_config(self):
        return self._tsync_config
