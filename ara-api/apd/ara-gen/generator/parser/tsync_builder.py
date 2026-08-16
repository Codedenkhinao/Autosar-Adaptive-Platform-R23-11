import logging

from generator.parser.tree_helper import to_str, get_element_or_none, to_list, int_or_unmodified, get_element_or_die
from generator.intermediate_model.tsync.time_sync_port_prototype_to_time_base_mapping import TimeSyncPortPrototypeToTimeBaseMapping
from generator.intermediate_model.tsync.synchronized_time_base_consumer import SynchronizedTimeBaseConsumer
from generator.intermediate_model.tsync.synchronized_time_base_provider import SynchronizedTimeBaseProvider
from generator.intermediate_model.tsync.synchronized_time_base_provider_interface import SynchronizedTimeBaseProviderInterface
from generator.intermediate_model.tsync.synchronized_time_base_consumer_interface import SynchronizedTimeBaseConsumerInterface
from generator.intermediate_model.tsync.global_time_domain import GlobalTimeDomain

class TsyncBuilder:
    def __init__(self, model):
        self.model = model
        self._log = logging.getLogger(__name__)
    
    def read_tsync_config(self, ar_machine):
        self._log.info("Parsing TS config for Machine {}".format(ar_machine.get_fqn()))
        result = {}
        tsync_mappings = self.__get_tsync_mapping()
        if len(tsync_mappings["provider"]) != 0 :
            values = tsync_mappings["provider"]
            network_tag = "NETWORK-TIME-PROVIDER-REF"
        elif len(tsync_mappings["consumer"]) != 0 : 
            values = tsync_mappings["consumer"]
            network_tag = "NETWORK-TIME-CONSUMER-REF"
            
        for value in values : 
            result["interfaceType"] = value.get_interfaceType()
            result["instanceSpecifier"] = value.get_instanceSpecifier()
            ar_global_time_eth = get_element_or_die(value.time_base_resource, network_tag)
            ar_global_time_domain = self._get_global_time_domain(ar_global_time_eth)
            result["timeBaseType"] = ar_global_time_domain.category
            result["globalTimeTxPeriod"] = ar_global_time_domain.global_time_tx_period
            return result
    

    
    def __get_tsync_mapping(self):
        self._log.info("Parsing TIME-SYNC-PORT-PROTOTYPE-TO-TIME-BASE-MAPPING")
        results = {}
        results["provider"] = list()
        results["consumer"] = list()
        ar_timebase_mappings = self.model.find_elements_of_type("TIME-SYNC-PORT-PROTOTYPE-TO-TIME-BASE-MAPPING")
        
        for ar_timebase_mapping in ar_timebase_mappings:
            process = self.model.find_referable(get_element_or_die(ar_timebase_mapping, "PROCESS-REF").text)
            short_name = get_element_or_die(ar_timebase_mapping, "SHORT-NAME")
            ar_time_base_resource_ref = get_element_or_die(ar_timebase_mapping, "TIME-BASE-RESOURCE-REF")
            interfaceType = ar_time_base_resource_ref.get("DEST")
            time_base_resource = self.model.find_referable(ar_time_base_resource_ref.text)
            
            if interfaceType == "SYNCHRONIZED-TIME-BASE-PROVIDER":
                time_sync_port_prototype = self.model.find_referable(get_element_or_die(ar_timebase_mapping, "TIME-SYNC-P-PORT-PROTOTYPE-IREF/TARGET-P-PORT-PROTOTYPE-REF").text)
                results["provider"].append(TimeSyncPortPrototypeToTimeBaseMapping(ar_timebase_mapping.get_fqn(), process,time_base_resource, time_sync_port_prototype))
            elif interfaceType == "SYNCHRONIZED-TIME-BASE-CONSUMER":
                time_sync_port_prototype = self.model.find_referable(get_element_or_die(ar_timebase_mapping, "TIME-SYNC-R-PORT-PROTOTYPE-IREF/TARGET-R-PORT-PROTOTYPE-REF").text)
                results["consumer"].append(TimeSyncPortPrototypeToTimeBaseMapping(ar_timebase_mapping.get_fqn(), process,time_base_resource, time_sync_port_prototype))
        
        return results
    
    def _get_sync_time_base_provider_interfaces(self, ar_ports):
        ar_tsync_p_ports = ar_ports.find_elements_with_attr("DEST", "SYNCHRONIZED-TIME-BASE-PROVIDER-INTERFACE")
        interfaces = []
        
        if len(ar_tsync_p_ports) != 0 :
            for ar_tsync_port in ar_tsync_p_ports:
                self._log.debug("Found a port with SYNCHRONIZED-TIME-BASE-PROVIDER-INTERFACE reference {}".format(
                    ar_tsync_port.text))
                ar_sync_time_base_provider_interface = self.model.find_referable(ar_tsync_port.text)
                interfaces.append(
                    SynchronizedTimeBaseProviderInterface(
                        ar_sync_time_base_provider_interface.get_fqn(),
                        get_element_or_none(ar_sync_time_base_provider_interface, "TIME-BASE-KIND")
                    )
                )

        return interfaces
    
    def _get_sync_time_base_consumer_interfaces(self, ar_ports):
        ar_tsync_r_ports = ar_ports.find_elements_with_attr("DEST", "SYNCHRONIZED-TIME-BASE-CONSUMER-INTERFACE")
        interfaces = []
        for ar_tsync_r_port in ar_tsync_r_ports:
            self._log.debug("Found a port with SYNCHRONIZED-TIME-BASE-CONSUMER-INTERFACE reference {}".format(
                ar_tsync_r_port.text))
            ar_sync_time_base_consumer_interface = self.model.find_referable(ar_tsync_r_port.text)
            interfaces.append(
                SynchronizedTimeBaseConsumerInterface(
                    ar_sync_time_base_consumer_interface.get_fqn()
                )
            )

        return interfaces
    
    def _get_global_time_domain(self, ar_global_time_eth):
        results = []
        
        global_time_domains = self.model.find_elements_of_type("GLOBAL-TIME-DOMAIN")
        for  global_time_domain in global_time_domains:
            if global_time_domain.get_fqn() == self.model.find_referable(ar_global_time_eth.text).getparent().get_fqn():
                gbt_domain = GlobalTimeDomain(global_time_domain.get_fqn())
                gbt_domain.domain_id = get_element_or_none(global_time_domain, "DOMAIN-ID")
                gbt_domain.category = get_element_or_none(global_time_domain, "CATEGORY")
                gbt_domain.global_time_tx_period = get_element_or_none(global_time_domain, "GLOBAL-TIME-DOMAIN-PROPERTYS/ETH-GLOBAL-TIME-DOMAIN-PROPS/MANAGED-COUPLING-PORTS/ETH-GLOBAL-TIME-MANAGED-COUPLING-PORT/GLOBAL-TIME-TX-PERIOD")
                return gbt_domain
        
        
            