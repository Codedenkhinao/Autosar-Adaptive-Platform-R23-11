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

from generator.parser.v50.parser_v50 import Parser_v50
from generator.parser.v51.network_binding_builder_v51 import NetworkBindingBuilder_v51
from generator.parser.v50.interface_builder_v50 import InterfaceBuilder_v50
from generator.parser.v51.execution_manifest_builder_v51 import ExecutionManifestBuilder_v51
from generator.parser.tree_helper import get_element_or_none, get_element_or_die, to_list, to_str
from generator.parser.tree_helper import float_as_stripped_str, positive_int

from generator.parser.exception_handling import handle_method_exceptions


class Parser_v51(Parser_v50):

    def __init__(self, model, args):
        super().__init__(model, args)
        self._interface_builder = InterfaceBuilder_v50(self.model, self._package_path_fallback)
        self._network_binding_builder = NetworkBindingBuilder_v51(self.model)
        self._execution_manfest = ExecutionManifestBuilder_v51(self.model)

    @handle_method_exceptions(error_string_template="{exception_text}")
    def get_unicast_address(self, machine):
        """ Returns unicast address: ip address and network mask """
        self._log.debug("Reading the ip address and network mask for Machine {}".format(machine.SHORT_NAME))
        unicast_refs = to_list(get_element_or_die(machine, "COMMUNICATION-CONNECTORS"
                                                           "/ETHERNET-COMMUNICATION-CONNECTOR"
                                                           "/UNICAST-NETWORK-ENDPOINT-REFS"
                                                           "/UNICAST-NETWORK-ENDPOINT-REF"))
        assert len(unicast_refs) == 1, "At most one UNICAST-NETWORK-ENDPOINT-REFS allowed for {}".format(
            machine.get_fqn())
        unicast_ref = unicast_refs[0]
        endpoint_info = self.model.find_referable(unicast_ref.text)
        ip_address = get_element_or_die(endpoint_info,
                                        "NETWORK-ENDPOINT-ADDRESSES"
                                        "/IPV-4-CONFIGURATION"
                                        "/IPV-4-ADDRESS")
        netmask = get_element_or_die(endpoint_info,
                                     "NETWORK-ENDPOINT-ADDRESSES"
                                     "/IPV-4-CONFIGURATION"
                                     "/NETWORK-MASK")
        gateway = get_element_or_die(endpoint_info,
                                     "NETWORK-ENDPOINT-ADDRESSES"
                                     "/IPV-4-CONFIGURATION"
                                     "/DEFAULT-GATEWAY")
        self._log.info("IP Address for Machine {} is {}".format(machine.SHORT_NAME, ip_address.text))
        self._log.info("Netmask for Machine {} is {}".format(machine.SHORT_NAME, netmask.text))
        self._log.info("Gateway for Machine {} is {}".format(machine.SHORT_NAME, gateway.text))
        return {'ip-address': ip_address.text, 'netmask': netmask.text, 'gateway': gateway.text}

    def _get_logging_usage(self, ar_process):
        self._log.debug("Looking for DLT applications for Process {}.".format(ar_process.SHORT_NAME))
        ar_dlt_application_process_mappings = self.model.find_elements_of_type("DLT-APPLICATION-TO-PROCESS-MAPPING",
                                                                               PROCESS_REF=ar_process.get_fqn())
        self._log.info("Found {} DLT applications for Process {}".format(len(ar_dlt_application_process_mappings),
                                                                         ar_process.SHORT_NAME))
        return len(ar_dlt_application_process_mappings) >= 1

    def _get_health_channel_external_status(self, ar_health_channels):
        self._log.debug("Looking for HealthChannel External Status.")
        health_channels_external_status = []
        for ar_health_channel in ar_health_channels:
            self._log.trace("Parsing HealthChannel {}.".format(ar_health_channel.SHORT_NAME))
            ar_health_channel_port_ref = get_element_or_die(ar_health_channel,
                                                            "HEALTH-CHANNEL-IREF/TARGET-R-PORT-PROTOTYPE-REF")
            ar_health_channel_port = self.model.find_referable(ar_health_channel_port_ref.text)
            ar_health_channel_interface_ref = get_element_or_die(ar_health_channel_port, "REQUIRED-INTERFACE-TREF")
            ar_notified_statuses = to_list(get_element_or_none(ar_health_channel,
                                                               "NOTIFIED-STATUSS"
                                                               "/HEALTH-CHANNEL-EXTERNAL-REPORTED-STATUS"))
            notified_statuses = []
            for ar_notified_status in ar_notified_statuses:
                self._log.info("Notified status with ID {} found for HealthChannel {}".format(
                    ar_notified_status.STATUS_ID, ar_health_channel.SHORT_NAME))
                notified_statuses.append({
                    "id": ar_notified_status.STATUS_ID,
                    "status": get_element_or_die(ar_notified_status, "STATUS-REF").text
                })
            process_ref = get_element_or_die(ar_health_channel, "PROCESS-REF")
            self._log.debug("Parsing HealthChannel {} finished".format(ar_health_channel.SHORT_NAME))
            health_channels_external_status.append({
                "short_name": ar_health_channel.SHORT_NAME,
                "health_channel": ar_health_channel_interface_ref.text,
                "notified_status": notified_statuses,
                "process": process_ref.text
            })
        self._log.trace("HealthChannel External status parsing finished.")
        return health_channels_external_status

    def _read_persistency_kvs_mappings(self, ar_process):
        self._log.debug("Reading the KEY-VALUE-STORAGE mappings for Process {}".format(ar_process.SHORT_NAME))

        result = []

        ar_mappings = self.model.find_elements_of_type(
            'PERSISTENCY-PORT-PROTOTYPE-TO-KEY-VALUE-STORAGE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())

        for ar_mapping in ar_mappings:
            self._log.trace("Parsing PERSISTENCY-PORT-PROTOTYPE-TO-KEY-VALUE-STORAGE-MAPPING {}"
                            .format(ar_mapping.SHORT_NAME))
            ar_kvs_ref = get_element_or_die(ar_mapping, "KEY-VALUE-STORAGE-REF")
            ar_kvs = self.model.find_referable(ar_kvs_ref.text)
            self._log.trace("Found KEY-VALUE-STORAGE {}".format(ar_kvs.get_fqn()))
            ar_kvs_uris = to_list(get_element_or_die(ar_kvs, "DEPLOYMENT-URIS/PERSISTENCY-DEPLOYMENT-URI"))
            ar_port_ref = get_element_or_die(ar_mapping, "PORT-PROTOTYPE-IREF/TARGET-PORT-PROTOTYPE-REF")

            redundancy_info = self._read_persistency_redundancy(ar_kvs)
            key_value_pairs = self._read_persistency_key_value_initial_value(ar_kvs)

            result.append(
                {
                    "instance_specifier": self._network_binding_builder.get_instance_specifier(ar_mapping),
                    "port_type_raw": ar_port_ref.get("DEST"),
                    "key_value_database": {
                        "fqn": ar_kvs.get_fqn(),
                        "uri": get_element_or_die(ar_kvs_uris[0], "URI"),
                        "strategy": to_str(get_element_or_none(ar_kvs, "UPDATE-STRATEGY")),
                        "redundancy_handlings": redundancy_info,
                        "key_value_pairs": key_value_pairs
                    },
                }
            )

        self._log.trace("Reading the KEY-VALUE-STORAGE mappings for Process {} finished.".format(ar_process.SHORT_NAME))

        return result

    def _read_persistency_file_mappings(self, ar_process):
        self._log.debug("Reading the FILE-STORAGE mappings for Process {}.".format(ar_process.SHORT_NAME))
        result = []

        ar_mappings = self.model.find_elements_of_type(
            'PERSISTENCY-PORT-PROTOTYPE-TO-FILE-STORAGE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())

        for ar_mapping in ar_mappings:
            self._log.trace("Parsing PERSISTENCY-PORT-PROTOTYPE-TO-FILE-STORAGE-MAPPING {}"
                            .format(ar_mapping.SHORT_NAME))
            ar_filearray_ref = get_element_or_die(ar_mapping, "FILE-STORAGE-REF")
            ar_filearray = self.model.find_referable(ar_filearray_ref.text)
            self._log.trace("Found FILE-STORAGE {}".format(ar_filearray.get_fqn()))
            ar_fs_uris = to_list(get_element_or_die(ar_filearray, "DEPLOYMENT-URIS/PERSISTENCY-DEPLOYMENT-URI"))
            ar_port_ref = get_element_or_die(ar_mapping, "PORT-PROTOTYPE-IREF/TARGET-PORT-PROTOTYPE-REF")

            redundancy_info = self._read_persistency_redundancy(ar_filearray)

            result.append(
                {
                    "instance_specifier": self._network_binding_builder.get_instance_specifier(ar_mapping),
                    "port_type_raw": ar_port_ref.get("DEST"),
                    "key_value_database": {
                        "fqn": ar_filearray.get_fqn(),
                        "uri": get_element_or_die(ar_fs_uris[0], "URI"),
                        "strategy": to_str(get_element_or_none(ar_filearray, "UPDATE-STRATEGY")),
                        "redundancy_handlings": redundancy_info
                    },
                }
            )

        self._log.trace("Reading the FILE-STORAGE mappings finished.")

        return result

    def _get_ucm_identifier(self, ar_machine):
        self._log.trace("Looking for UCM Module Instantiations.")
        ar_ucm_master_identifier = get_element_or_none(ar_machine, "MODULE-INSTANTIATIONS"
                                                                   "/UCM-MASTER-MODULE-INSTANTIATION"
                                                                   "/IDENTIFIER")
        if ar_ucm_master_identifier is not None:
            return ar_ucm_master_identifier
        ar_ucm_subordinate_identifier = get_element_or_none(ar_machine, "MODULE-INSTANTIATIONS"
                                                                        "/UCM-SUBORDINATE-MODULE-INSTANTIATION"
                                                                        "/IDENTIFIER")
        return ar_ucm_subordinate_identifier

    def _read_memory_usage(self, ar_startup_config):
        self._log.debug("Reading MEMORY-CONSUMPTION from {}".format(ar_startup_config.get_fqn()))
        ar_memory_usage = get_element_or_none(
            ar_startup_config, "RESOURCE-CONSUMPTION/MEMORY-USAGES/MEMORY-USAGE/MEMORY-CONSUMPTION")
        if ar_memory_usage:
            return positive_int(to_str(ar_memory_usage))
        return None

    def _get_alive_supervisions(self, ar_supervision):
        alive_supervisions = super()._get_alive_supervisions(ar_supervision)
        for alive_supervision in alive_supervisions:
            ar_alive_supervision = self.model.find_elements_of_type("ALIVE-SUPERVISION",SHORT_NAME=alive_supervision.get("short_name"))
            assert len(ar_alive_supervision) == 1, "Alive supervision cannot be distinguished by its short name."
            alive_supervision["terminating_checkpoint"] = self.model.find_referable(get_element_or_die(ar_alive_supervision[0],"TERMINATING-CHECKPOINT-REF").text).get_fqn()
            alive_supervision["terminating_checkpoint_timeout_until_termination"] = get_element_or_die(ar_alive_supervision[0], "TERMINATING-CHECKPOINT-TIMEOUT-UNTIL-TERMINATION")
        return alive_supervisions

