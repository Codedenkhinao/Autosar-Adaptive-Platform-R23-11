"""
Eth Global Time Managed coupling port class.
"""

from typing import List

class EthGlobalTimeManagedCouplingPort(object):
    def __init__(self, fqn, ar_model):
        self.fqn = fqn
        self.__global_time_tx_period = None


    @property
    def name(self):
        return self.fqn.split("/")[-1]

    @property
    def global_time_tx_period(self):
        return self.__global_time_tx_period
    
    @global_time_tx_period.setter
    def global_time_tx_period(self, global_time_tx_period):
        if global_time_tx_period is not None:
            self.__global_time_tx_period = float(global_time_tx_period)
        else:
            self.__global_time_tx_period = None