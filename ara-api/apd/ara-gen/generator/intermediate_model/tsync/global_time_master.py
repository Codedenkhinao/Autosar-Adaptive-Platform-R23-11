"""
Eth Global Time Master class.
"""

from typing import List

class GlobalTimeMaster(object):
    def __init__(self, fqn, ar_model):
        self.fqn = fqn
        self.__communication_connector = None
        self.__is_system_wide_global_time_master = None
        self.__sync_period = None

    @property
    def name(self):
        return self.fqn.split("/")[-1]
