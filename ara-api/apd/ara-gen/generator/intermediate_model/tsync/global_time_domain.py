"""
Global Time Domain class.
"""
from generator.parser.tree_helper import to_str, get_element_or_none, to_list, int_or_unmodified, get_element_or_die
from typing import List

class GlobalTimeDomain(object):
    def __init__(self, fqn):
        self.fqn = fqn
        self.__category = None
        self.__domain_id = None
        self.__global_time_domain_property = None
        self.__global_time_masters = []
        self.__slaves = []
        self.__global_time_tx_period = None


    @property
    def name(self):
        return self.fqn.split("/")[-1]
    
    @property
    def domain_id(self):
        return self.__domain_id
    
    @domain_id.setter
    def domain_id(self, domain_id):
        if domain_id is not None:
            self.__domain_id = int_or_unmodified(domain_id)
        else:
            self.__domain_id = None
            
    @property
    def category(self):
        return self.__category
    
    @category.setter
    def category(self, category):
        if category == "SYNCHRONIZED":
            self.__category = "Synchronized"
        elif category == "OFFSET":
            self.__category = "Off-set"
        else:
            self.__category = None

    @property
    def global_time_tx_period(self):
        return self.__global_time_tx_period
    
    @global_time_tx_period.setter
    def global_time_tx_period(self, global_time_tx_period):
        if global_time_tx_period is not None:
            self.__global_time_tx_period = float(global_time_tx_period)
        else:
            self.__global_time_tx_period = None