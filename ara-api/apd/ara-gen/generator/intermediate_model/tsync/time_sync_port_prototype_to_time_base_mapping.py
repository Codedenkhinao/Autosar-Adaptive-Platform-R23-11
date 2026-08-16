"""
Time Sync Port Prototype To Time Base Mapping class.
"""

from typing import List

class TimeSyncPortPrototypeToTimeBaseMapping(object):
    def __init__(self, fqn , process ,time_base_resource, time_sync_port_prototype):
        self.fqn = fqn
        self.__process = process
        self.__time_base_resource = time_base_resource
        self.__time_sync_port_prototype = time_sync_port_prototype

    @property
    def name(self):
        return self.fqn.split("/")[-1]
    
    @property
    def process(self):
        return self.__process
    
    @property
    def time_base_resource(self):
        return self.__time_base_resource
    
    @property
    def time_sync_port_prototype(self):
        return self.__time_sync_port_prototype
    
    def get_interfaceType(self):
        if self.__time_base_resource.short_tag() == "SYNCHRONIZED-TIME-BASE-PROVIDER":
            return "SynchronizedTimeBaseProvider"
        elif self.__time_base_resource.short_tag() == "SYNCHRONIZED-TIME-BASE-CONSUMER":
            return "SynchronizedTimeBaseConsumer"
        else:
            return None
        
    def get_instanceSpecifier(self):
        return self.__time_sync_port_prototype.get_fqn().split("/")[-1]
            
