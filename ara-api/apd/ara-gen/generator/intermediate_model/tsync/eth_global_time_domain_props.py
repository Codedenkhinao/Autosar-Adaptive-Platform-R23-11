"""
Eth Global Time Domain Props class.
"""

from typing import List

class EthGlobalTimeDomainProps(object):
    def __init__(self, fqn, ar_model):
        self.fqn = fqn
        self.__managed_coupling_ports = []


    @property
    def name(self):
        return self.fqn.split("/")[-1]

    