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

# pylint: disable=too-many-lines,too-many-public-methods
import sys

from generator.parser.default_parser import DefaultParser
from generator.parser.v49.interface_builder_v49 import InterfaceBuilder_v49
from generator.parser.v49.network_binding_builder_v49 import NetworkBindingBuilder_v49
from generator.parser.v49.execution_manifest_builder_v49 import ExecutionManifestBuilder_v49
from generator.parser.tree_helper import get_element_or_die, get_element_or_none, to_list, to_str, positive_int
from generator.intermediate_model.persistency.kvs_interface import KvsInterface

class Parser_v49(DefaultParser):

    def __init__(self, model, args):
        super().__init__(model, args)
        self._interface_builder = InterfaceBuilder_v49(self.model, self._package_path_fallback)
        self._network_binding_builder = NetworkBindingBuilder_v49(self.model)
        self._execution_manfest = ExecutionManifestBuilder_v49(self.model)


    def read_logtrace_info(self, ar_process):
        result = {"default_log_level": "", "file_path": "", "log_modes": [], "process_desc": "", "process_id": "" }
        ar_dlt_log_channel_to_process_mappings = self.model.find_elements_of_type("DLT-LOG-CHANNEL-TO-PROCESS-MAPPING", PROCESS_REF=ar_process.get_fqn())
        if ar_dlt_log_channel_to_process_mappings:

            if len(ar_dlt_log_channel_to_process_mappings) > 1:
                self._log.warning("More than one DLT-LOG-CHANNEL-TO-PROCESS-MAPPING found for {}! "
                                  "The first match is used".format(ar_process.get_fqn()))

            ar_dlt_log_channel_to_process_mapping = ar_dlt_log_channel_to_process_mappings[0]
            ar_dlt_log_channel_ref = get_element_or_die(ar_dlt_log_channel_to_process_mapping, "DLT-LOG-CHANNEL-REF")
            ar_dlt_log_channel = self.model.find_referable(ar_dlt_log_channel_ref.text)

            result = {
                "default_log_level": to_str(get_element_or_none(ar_dlt_log_channel, "LOG-TRACE-DEFAULT-LOG-LEVEL")),
                "file_path"        : to_str(get_element_or_none(ar_dlt_log_channel, "LOG-TRACE-FILE-PATH")),
                "log_modes"        : [],
                "process_desc"     : to_str(get_element_or_none(ar_dlt_log_channel, "APPLICATION-DESCRIPTION")),
                "process_id"       : to_str(get_element_or_none(ar_dlt_log_channel, "APPLICATION-ID")),
            }

            result["use"] = self._get_logging_usage(ar_process)

            ar_log_modes = get_element_or_none(ar_dlt_log_channel, "LOG-TRACE-LOG-MODES/LOG-TRACE-LOG-MODE")
            ar_log_modes = to_list(ar_log_modes)
            for ar_log_mode in ar_log_modes:
                result["log_modes"].append(ar_log_mode.text)

        return result

    def _check_mandatory_fg_states_or_die(self, function_group):
        self._log.info("Checking mandatory states of FunctionGroup {}".format(function_group))
        self._check_off_state_or_die(function_group)
        if function_group == "MachineFG":
            self._check_mandatory_machine_states_or_die(function_group)

        hasVerifyState = any(state["state_name"] == "Verify" for state in function_group)
        if not hasVerifyState:
            raise RuntimeError("Missing mandatory Verify FunctionGroup State")


    def _read_machine_states(self, ar_machine):
        self._log.info("Reading the MachineFG states for Machine {}".format(ar_machine.get_fqn()))
        result = {}
        fg_states = {}
        machine_states = []

        ar_process_refs = set()
        self._log.debug("Reading the ProcessToMachineMappings for Machine {}".format(ar_machine.get_fqn()))
        ar_proc_to_machine_mappings = self.model.find_elements_of_type("PROCESS-TO-MACHINE-MAPPING", MACHINE_REF=ar_machine.get_fqn())
        for mapping in ar_proc_to_machine_mappings:
            ar_process_ref = get_element_or_none(mapping, "PROCESS-REF")
            if ar_process_ref is not None:
                ar_process_refs.add(ar_process_ref)

        ar_related_software_clusters = set()
        self._log.trace("Searching for all SoftwareClusters.")
        ar_software_clusters = self.model.find_elements_of_type("SOFTWARE-CLUSTER")
        for ar_software_cluster in ar_software_clusters:
            ar_contained_process_refs = get_element_or_none(ar_software_cluster, "CONTAINED-PROCESS-REFS/CONTAINED-PROCESS-REF")
            if ar_contained_process_refs and set(ar_contained_process_refs).issubset(ar_process_refs):
                ar_related_software_clusters.add(ar_software_cluster)

        if len(ar_related_software_clusters) == 0:
            self._log.warning("No valid SOFTWARE-CLUSTER found for {}!".format(ar_machine.get_fqn()))

        machine_fg_present = False
        ar_function_groups = []
        for ar_related_software_cluster in ar_related_software_clusters:
            self._log.debug("Getting the claimed FunctionGroups of SoftwareCluster {}".format(
                            ar_related_software_cluster.get_fqn()))
            ar_claimed_function_group_refs = get_element_or_none(ar_related_software_cluster, "CLAIMED-FUNCTION-GROUP-REFS/CLAIMED-FUNCTION-GROUP-REF")
            ar_claimed_function_group_refs = to_list(ar_claimed_function_group_refs)
            for ar_claimed_function_group_ref in ar_claimed_function_group_refs:
                ar_function_group = self.model.find_referable(ar_claimed_function_group_ref.text)
                function_group_name = ar_function_group.SHORT_NAME
                if function_group_name == "MachineFG":
                    # constr_1789: Scope of machine function group
                    # The functionGroup that represents the machine function group (see [TPS_MANI_01330]) shall only be referenced
                    # in the role claimedFunctionGroup by a SoftwareCluster of category PLATFORM_CORE.
                    ar_software_cluster_category = get_element_or_none(ar_related_software_cluster, "CATEGORY")
                    if ar_software_cluster_category.text != "PLATFORM_CORE":
                        self._log.warning("Related SOFTWARE-CLUSTER {} that claims the MachineFG must be of category"
                                          "PLATFORM_CORE".format(ar_related_software_cluster.get_fqn()))
                        continue
                    # TPS_MANI_01330: Definition of machine function group
                    # Exactly one functionGroup shall exist that has the shortName "MachineFG"
                    if machine_fg_present:
                        self._log.warning("Multiple MachineFGs mapped onto the same machine {}! Only using the first"
                                          .format(ar_machine.get_fqn()))
                        continue
                    machine_fg_present = True
                ar_function_groups.append(ar_function_group)

        for ar_function_group in ar_function_groups:
            mode_group_prototype_name = ar_function_group.SHORT_NAME
            # mode_group_prototype_fqn = ar_function_group.get_fqn()
            ar_mode_declaration_group_ref = get_element_or_none(ar_function_group, "TYPE-TREF")
            if ar_mode_declaration_group_ref:
                ar_mode_declaration_group = self.model.find_referable(ar_mode_declaration_group_ref.text)
                ar_mode_declarations = get_element_or_none(ar_mode_declaration_group, "MODE-DECLARATIONS/MODE-DECLARATION")
                ar_mode_declarations = to_list(ar_mode_declarations)
                for ar_mode_declaration in ar_mode_declarations:
                    mode_name = ar_mode_declaration.SHORT_NAME
                    mode_description = {"state_name": mode_name, "timeout": None}
                    if mode_group_prototype_name == "MachineFG":
                        machine_states.append(mode_description)
                    else:
                        if mode_group_prototype_name in fg_states:
                            fg_states[mode_group_prototype_name].append(mode_description)
                        else:
                            fg_states[mode_group_prototype_name] = [mode_description]

        if machine_states:
          self._check_mandatory_fg_states_or_die(machine_states)

        for group in fg_states:
          self._check_mandatory_fg_states_or_die(fg_states[group])

        result["machine_states"] = sorted(machine_states, key = lambda x: x["state_name"])
        flat_fg_states = []
        for (key, value) in fg_states.items():
            value.sort(key = lambda x: x["state_name"])
            flat_fg_states.append({"function_group": key, "states": value})
        result["fg_states"] = sorted(flat_fg_states, key = lambda x: x["function_group"])

        return result


    def _read_persistency_kvs_mappings(self, ar_process):
        self._log.debug("Getting the KeyValueStorage mappings for Process {}".format(ar_process.SHORT_NAME))
        result = []

        ar_mappings = self.model.find_elements_of_type(
            'PERSISTENCY-PORT-PROTOTYPE-TO-KEY-VALUE-STORAGE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())

        for ar_mapping in ar_mappings:
            self._log.trace("Parsing PERSISTENCY-PORT-PROTOTYPE-TO-KEY-VALUE-STORAGE-MAPPING for mapping {}"
                            .format(ar_mapping.SHORT_NAME))
            ar_kvs_ref = get_element_or_die(ar_mapping, "KEY-VALUE-STORAGE-REF")
            ar_kvs = self.model.find_referable(ar_kvs_ref.text)
            self._log.trace("Found KeyValueStorage {}".format(ar_kvs.get_fqn()))
            ar_port_ref = get_element_or_die(ar_mapping, "PORT-PROTOTYPE-IREF/TARGET-PORT-PROTOTYPE-REF")

            redundancy_info = self._read_persistency_redundancy(ar_kvs)

            result.append(
                {
                    "instance_specifier": self._network_binding_builder.get_instance_specifier(ar_mapping),
                    "port_type_raw": ar_port_ref.get("DEST"),
                    "key_value_database": {
                        "fqn": ar_kvs.get_fqn(),
                        "uri": to_str(get_element_or_die(ar_kvs, "URI")),
                        "strategy": to_str(get_element_or_none(ar_kvs, "UPDATE-STRATEGY")),
                        "redundancy_handlings": redundancy_info,
                    },
                }
            )

        self._log.debug("Reading the KeyValueStorage mappings for Process {} finished.".format(
            ar_process.SHORT_NAME))

        return result


    def _read_persistency_file_mappings(self, ar_process):
        self._log.debug("Reading the FileStorage mappings for Process {}.".format(ar_process.SHORT_NAME))
        result = []

        ar_mappings = self.model.find_elements_of_type(
            'PERSISTENCY-PORT-PROTOTYPE-TO-FILE-STORAGE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())

        for ar_mapping in ar_mappings:
            self._log.trace("Parsing PersistencyPortPrototypeToFileStorageMapping {}".format(
                ar_mapping.SHORT_NAME))
            ar_filearray_ref = get_element_or_die(ar_mapping, "FILE-STORAGE-REF")
            ar_filearray = self.model.find_referable(ar_filearray_ref.text)
            self._log.trace("Found FileStorage {}".format(ar_filearray.get_fqn()))
            ar_port_ref = get_element_or_die(ar_mapping, "PORT-PROTOTYPE-IREF/TARGET-PORT-PROTOTYPE-REF")

            redundancy_info = self._read_persistency_redundancy(ar_filearray)

            result.append(
                {
                    "instance_specifier": self._network_binding_builder.get_instance_specifier(ar_mapping),
                    "port_type_raw": ar_port_ref.get("DEST"),
                    "key_value_database": {
                        "fqn": ar_filearray.get_fqn(),
                        "uri": to_str(get_element_or_die(ar_filearray, "URI")),
                        "strategy": to_str(get_element_or_none(ar_filearray, "UPDATE-STRATEGY")),
                        "redundancy_handlings": redundancy_info
                    },
                }
            )

        self._log.debug("Reading the FileStorage mappings finished.")

        return result


    # @uptrace{TPS_MANI_01180}
    def _get_persistency_interfaces(self, ar_ports):
        ar_persistency_ports = ar_ports.find_elements_with_attr("DEST", "PERSISTENCY-KEY-VALUE-STORAGE-INTERFACE")
        interfaces = []
        for ar_persistency_port in ar_persistency_ports:
            self._log.debug("Found a port with KEY-VALUE-STORAGE-INTERFACE reference {}".format(
                ar_persistency_port.text))
            ar_per_interface = self.model.find_referable(ar_persistency_port.text)
            interfaces.append(
                KvsInterface(
                    ar_per_interface.get_fqn(),
                    self._get_persistency_types(ar_per_interface)
                )
            )

        return interfaces
