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

from generator.parser.exception_handling import handle_method_exceptions
from generator.parser.v49.parser_v49 import Parser_v49
from .interface_builder_v50 import InterfaceBuilder_v50
from .network_binding_builder_v50 import NetworkBindingBuilder_v50
from generator.parser.tree_helper import get_element_or_die, get_element_or_none, to_list, to_str

class Parser_v50(Parser_v49):

    def __init__(self, model, args):
        super().__init__(model, args)
        self._interface_builder = InterfaceBuilder_v50(self.model, self._package_path_fallback)
        self._network_binding_builder = NetworkBindingBuilder_v50(self.model)

    def read_logtrace_info(self, ar_process):
        self._log.debug("Reading logging information for process {}".format(ar_process.get_fqn()))
        result = {"default_log_level": "", "file_path": "", "log_modes": [], "process_desc": "", "process_id": "" }

        self.add_dlt_sinks(ar_process, result)

        dlt_application = self.get_dlt_application(ar_process)

        if dlt_application is not None:
            result["process_desc"] = to_str(get_element_or_none(dlt_application, "APPLICATION-DESCRIPTION"))
            result["process_id"] = to_str(get_element_or_none(dlt_application, "APPLICATION-ID"))

        # ar_log_modes are translated from the existence of LOG-AND-TRACE-INSTANTIATION on the machine
        # obtain machine via PROCESS-TO-MACHINE-MAPPING
        ar_machine = self.model.find_elements_of_type("PROCESS-TO-MACHINE-MAPPING", PROCESS_REF=ar_process.get_fqn())
        if len(ar_machine) > 0:
            if len(ar_machine) > 1:
                self._log.warning("The process {} is mapped to more than one MACHINE. "
                                  "First mapped machine is used for DLT modes.".format(ar_process.get_fqn()))
            ar_machine = self.model.find_referable(get_element_or_die(ar_machine[0], "MACHINE-REF").text)

        if ar_machine is not None:
            self.add_dlt_modes(ar_machine, result)

        result["use"] = self._get_logging_usage(ar_process)

        return result

    def dlt_sink_to_mode(self, sink):
        # decision based on category, use "CONSOLE" as default
        category = get_element_or_none(sink, "CATEGORY")

        if category is not None:
            switcher = {"DLT_LOGSINK_REMOTE" : "NETWORK", "DLT_LOGSINK_CONSOLE" : "CONSOLE", "DLT_LOGSINK_FILE" : "FILE" }
            return switcher.get(category.text, "CONSOLE")
        return "CONSOLE"


    def add_dlt_modes(self, ar_machine, result):
        self._log.debug("Looking for LogSinks for Machine {}".format(ar_machine.get_fqn()))
        sinkReferences = get_element_or_none(ar_machine, "MODULE-INSTANTIATIONS/LOG-AND-TRACE-INSTANTIATION/LOG-SINK-REFS")

        if sinkReferences is None:
            self._log.trace("No LogSinks found for Machine{}".format(ar_machine.get_fqn()))
            return

        for sinkReference in sinkReferences.find_elements_of_type("LOG-SINK-REF"):
            self._log.debug("Getting log mode for LogSink {}".format(sinkReference.text))
            result["log_modes"].append(self.dlt_sink_to_mode(self.model.find_referable(sinkReference.text)))


    def add_dlt_sinks(self, process, result):
        self._log.debug("Scanning DltLogSinkToPortPrototypeMappings for process {}".format(process.get_fqn()))
        mappings = self.model.find_elements_of_type("DLT-LOG-SINK-TO-PORT-PROTOTYPE-MAPPING", PROCESS_REF=process.get_fqn())
        if mappings is None or len(mappings) == 0:
            self._log.debug("No DltLogSinkToPortPrototypeMappings found for process {}".format(process.get_fqn()))
            return None

        if len(mappings) > 1:
            self._log.warning("More than one DLT-LOG-SINK-TO-PORT-PROTOTYPE-MAPPING found for {}! "
                              "The first match is used".format(process.get_fqn()))

        sinkReferences = mappings[0].find_elements_of_type("DLT-LOG-SINK-REF")

        for sinkReference in sinkReferences:
            self.add_dlt_sink(result, sinkReference)


    def add_dlt_sink(self, result, sinkReference):
        dlt_sink = self.model.find_referable(sinkReference.text)
        if dlt_sink is not None:
            # Remark: constr_5277 ensures attribute exclusivity per category. In the case of overlapping definitions the last wins.
            default_log_level = get_element_or_none(dlt_sink, "DEFAULT-LOG-THRESHOLD")
            if default_log_level:
                default_log_level_str = to_str(default_log_level)
                self._log.trace("Default log level for DltSink {} is {}".format(
                    dlt_sink.SHORT_NAME, default_log_level_str))
                result["default_log_level"] = default_log_level_str

            path = get_element_or_none(dlt_sink, "PATH")
            if path is not None:
                path_str = to_str(path)
                self._log.trace("File path of DltSink is {}".format(path_str))
                result["file_path"] = path_str


    def get_dlt_application(self, process):
        self._log.debug("Scanning for DLT-APPLICATION-TO-PROCESS-MAPPING for process {}".format(process.get_fqn()))
        mappings = self.model.find_elements_of_type("DLT-APPLICATION-TO-PROCESS-MAPPING", PROCESS_REF=process.get_fqn())
        if mappings is None or len(mappings) == 0:
            return None

        if len(mappings) > 1:
            self._log.warning("More than one DLT-APPLICATION-TO-PROCESS-MAPPING found for %s! The first match is used", process.get_fqn())

        applicationRef = get_element_or_none(mappings[0], "DLT-APPLICATION-REF")

        if applicationRef is None:
            self._log.trace("No DLT-APPLICATION-TO-PROCESS-MAPPING found for process {}".format(process.get_fqn()))
            return None

        self._log.debug("Found DLT-APPLICATION {}".format(applicationRef.text))
        return self.model.find_referable(applicationRef.text)


    @handle_method_exceptions(error_string_template="{exception_text}")
    def get_sd_port(self, machine):  # pylint: disable=no-self-use
        """ Returns service discovery port number """
        self._log.debug("Getting service discovery port number for machine {}".format(machine.get_fqn()))
        sd_port = get_element_or_none(machine,
                              "SERVICE-DISCOVERY-CONFIGS"
                              "/SOMEIP-SERVICE-DISCOVERY"
                              "/SOMEIP-SERVICE-DISCOVERY-PORT")
        if not sd_port:
            return None
        return sd_port.text


    def get_sd_ip(self, machine):
        """ Returns multicast (service discovery) ip address """
        self._log.debug("Getting service discovery ip address for machine {}.".format(machine.get_fqn()))
        multicast_sd_ref = get_element_or_none(machine,
                                       "SERVICE-DISCOVERY-CONFIGS"
                                       "/SOMEIP-SERVICE-DISCOVERY"
                                       "/MULTICAST-SD-IP-ADDRESS-REF")
        if not multicast_sd_ref:
            return None
        endpoint_info = self.model.find_referable(multicast_sd_ref.text)
        ip_address = get_element_or_die(endpoint_info,
                                 "NETWORK-ENDPOINT-ADDRESSES"
                                 "/IPV-4-CONFIGURATION"
                                 "/IPV-4-ADDRESS")
        return ip_address.text

    def _get_alive_supervisions(self, ar_supervision):
        alive_supervisions = super()._get_alive_supervisions(ar_supervision)
        for alive_supervision in alive_supervisions:
            ar_alive_supervision = self.model.find_elements_of_type("ALIVE-SUPERVISION", SHORT_NAME=alive_supervision.get("short_name"))
            assert len(ar_alive_supervision) == 1, "Alive supervision cannot be distinguished by its short name."
            alive_supervision["failed_reference_cycles_tolerance"] = get_element_or_die(ar_alive_supervision[0], "FAILED-REFERENCE-CYCLES-TOLERANCE")
        return alive_supervisions

    def _get_deadline_supervisions(self, ar_supervision):
        self._log.debug("Checking for Deadline Supervisions for Supervision {}".format(ar_supervision.get_fqn()))
        ar_deadline_supervisions = to_list(get_element_or_none(ar_supervision, "DEADLINE-SUPERVISIONS/DEADLINE-SUPERVISION"))
        deadline_supervisions = []
        for ar_deadline_supervision in ar_deadline_supervisions:
            self._log.debug("Found Deadline Supervision {}".format(ar_deadline_supervision.SHORT_NAME))
            ar_checkpoint_transition = self.model.find_referable(get_element_or_die(ar_deadline_supervision, "TRANSITION-REF").text)
            ar_checkpoint_transition_source = self.model.find_referable(get_element_or_die(ar_checkpoint_transition, "SOURCE-REF").text)
            ar_checkpoint_transition_target = self.model.find_referable(get_element_or_die(ar_checkpoint_transition, "TARGET-REF").text)
            deadline_supervisions.append({
                "short_name": get_element_or_die(ar_deadline_supervision, "SHORT-NAME"),
                "path": ar_deadline_supervision.get_fqn(),
                "max_deadline": get_element_or_die(ar_deadline_supervision, "MAX-DEADLINE"),
                "min_deadline": get_element_or_die(ar_deadline_supervision, "MIN-DEADLINE"),
                "transition_source": ar_checkpoint_transition_source.get_fqn(),
                "transition_target": ar_checkpoint_transition_target.get_fqn()
            })
        return deadline_supervisions

    def _get_no_checkpoint_supervisions(self, ar_global_supervision):
        self._log.debug("Checking for NO-CHECKPOINT-SUPERVISIONs in GLOBAL-SUPERVISION {}".format(ar_global_supervision.get_fqn()))
        ar_no_checkpoint_supervisions = to_list(get_element_or_none(ar_global_supervision, "NO-CHECKPOINT-SUPERVISIONS/NO-CHECKPOINT-SUPERVISION"))
        checkpoint_refs = []
        # TBD: need to check if no supervision checkpoint is already coverred by no supervision
        # or left this rule check to config tool?
        for ar_no_checkpoint_supervision in ar_no_checkpoint_supervisions:
            checkpoint_refs.append({
                "short_name": get_element_or_die(ar_no_checkpoint_supervision, "SHORT-NAME"),
                "path": ar_no_checkpoint_supervision.get_fqn(),
                "checkpoint_ref": get_element_or_die(ar_no_checkpoint_supervision, "CHECKPOINT-REFS/CHECKPOINT-REF").text
                })
        return checkpoint_refs

    def _get_no_supervisions(self, ar_global_supervision):
        self._log.debug("Checking for NO-SUPERVISION in GLOBAL-SUPERVISION {}".format(ar_global_supervision.get_fqn()))
        ar_no_supervisions = to_list(get_element_or_none(ar_global_supervision, "NO-SUPERVISIONS/NO-SUPERVISION"))
        no_supervisions = []
        for ar_no_supervision in ar_no_supervisions:
            self._log.info("Found NO-SUPERVISION {} for GLOBAL-SUPERVISION {}".format(ar_no_supervision.get_fqn(),
                                                                                      ar_global_supervision.get_fqn()))
            ar_process = self.model.find_referable(get_element_or_die(ar_no_supervision, "PROCESS-REF").text) # constr_3675
            ar_context_root_swc = self.model.find_referable(get_element_or_die(ar_no_supervision, "TARGET-PHM-SUPERVISED-ENTITY-IREF/CONTEXT-ROOT-SW-COMPONENT-PROTOTYPE-REF").text)
            ar_target_port = self.model.find_referable(get_element_or_die(ar_no_supervision, "TARGET-PHM-SUPERVISED-ENTITY-IREF/TARGET-R-PORT-PROTOTYPE-REF").text)

            root_swc_short_name = get_element_or_die(ar_context_root_swc, "SHORT-NAME")
            executable_short_name = get_element_or_die(ar_context_root_swc.getparent(), "SHORT-NAME")
            port_short_name = get_element_or_die(ar_target_port, "SHORT-NAME")
            se_instance_specifier = '/'.join([executable_short_name.text, root_swc_short_name.text, port_short_name.text])

            no_supervisions.append({
              "short_name": get_element_or_die(ar_no_supervision, "SHORT-NAME"),
              "path": ar_no_supervision.get_fqn(),
              "process": ar_process.get_fqn(),
              "se_instance_specifier": se_instance_specifier
            })
        return no_supervisions

    def _get_global_supervisions(self, ar_phm_contribution):
        self._log.debug("Checking for GLOBAL-SUPERVISIONs in PHM-CONTRIBUTION {}".format(ar_phm_contribution.get_fqn()))
        ar_global_supervisions = to_list(get_element_or_none(ar_phm_contribution, "GLOBAL-SUPERVISIONS/GLOBAL-SUPERVISION"))
        global_supervisions = []
        for ar_global_supervision in ar_global_supervisions:
            self._log.info("Parsing GLOBAL-SUPERVISION {}".format(ar_global_supervision.get_fqn()))
            global_supervision_short_name = get_element_or_die(ar_global_supervision, "SHORT-NAME")
            ar_supervision_modes = to_list(get_element_or_none(ar_global_supervision, "SUPERVISION-MODES/SUPERVISION-MODE"))
            supervision_modes = []
            for supervision_mode in ar_supervision_modes:
                self._log.info("Parsing SUPERVISION-MODE {}".format(supervision_mode.SHORT_NAME))
                mode_short_name = get_element_or_die(supervision_mode, "SHORT-NAME")
                expired_supervision_tolerance = get_element_or_die(supervision_mode, "EXPIRED-SUPERVISION-TOLERANCE")
                ar_active_supervision_refs = to_list(get_element_or_die(supervision_mode, "ACTIVE-SUPERVISION-REFS/ACTIVE-SUPERVISION-REF"))
                active_supervisions = [ar_active_supervision_ref.text for ar_active_supervision_ref in ar_active_supervision_refs]
                ar_mode_condition = self.model.find_referable(get_element_or_die(supervision_mode, "MODE-CONDITION-REF").text)
                ar_state_references = to_list(get_element_or_die(ar_mode_condition, "STATE-REFERENCES/FUNCTION-GROUP-PHM-STATE-REFERENCE")) # constr_3627
                state_refs = []
                for ar_state_ref in ar_state_references:
                    group_ref = get_element_or_die(ar_state_ref, "FUNCTION-GROUP-STATE-IREF/CONTEXT-MODE-DECLARATION-GROUP-PROTOTYPE-REF")
                    state_ref = get_element_or_die(ar_state_ref, "FUNCTION-GROUP-STATE-IREF/TARGET-MODE-DECLARATION-REF")
                    group = self.model.find_referable(group_ref.text)
                    state = self.model.find_referable(state_ref.text)
                    state_refs.append({"name": group.get_fqn(), "state": get_element_or_die(state, "SHORT-NAME")})
                supervision_modes.append({
                    "short_name": mode_short_name,
                    "active_supervisions": active_supervisions,
                    "expired_supervision_tolerance": expired_supervision_tolerance,
                    "function_group_states": state_refs
                })
            alive_supervisions = self._get_alive_supervisions(ar_global_supervision)
            deadline_supervisions = self._get_deadline_supervisions(ar_global_supervision)
            logical_supervisions = self._get_logical_supervisions(ar_global_supervision)
            no_supervisions = self._get_no_supervisions(ar_global_supervision)
            no_supervision_checkpoints = self._get_no_checkpoint_supervisions(ar_global_supervision)
            global_supervisions.append({
                "short_name": global_supervision_short_name,
                "supervision_modes": supervision_modes,
                "alive_supervisions": alive_supervisions,
                "deadline_supervisions": deadline_supervisions,
                "logical_supervisions": logical_supervisions,
                "no_supervisions": no_supervisions,
                "no_supervision_checkpoints": no_supervision_checkpoints
            })

        return global_supervisions

    def read_phm_config(self, ar_machine):
        self._log.debug("Reading the PHM config of Machine {}".format(ar_machine.SHORT_NAME))
        result = {}
        ar_phm_contributions = self._get_all_phm_contributions(ar_machine)
        global_supervisions = []
        supervision_checkpoints = []
        health_channels_supervision = []
        health_channels_external = []
        if ar_phm_contributions:
            result["version"] = 50
            for ar_phm_contribution in ar_phm_contributions:
                self._log.info("Parsing PHM-CONTRIBUTION {} for Machine {}"
                               .format(ar_phm_contribution.get_fqn(), ar_machine.SHORT_NAME))
                supervision_checkpoints += self._get_supervision_checkpoints(ar_phm_contribution)
                global_supervisions += self._get_global_supervisions(ar_phm_contribution)
                ar_health_channels_external = to_list(get_element_or_none(ar_phm_contribution, "HEALTH-CHANNELS/HEALTH-CHANNEL-EXTERNAL-STATUS"))
                ar_health_channels_global_supervision = to_list(get_element_or_none(ar_phm_contribution, "HEALTH-CHANNELS/HEALTH-CHANNEL-SUPERVISION"))
                health_channels_supervision += self._get_health_channels_supervision(ar_health_channels_global_supervision)
                health_channels_external += self._get_health_channel_external_status(ar_health_channels_external)

        result["global_supervisions"] = sorted(global_supervisions, key = lambda x: x["short_name"])
        result["supervision_checkpoints"] = sorted(supervision_checkpoints, key = lambda x: x["short_name"])
        result["health_channels_supervision"] = sorted(health_channels_supervision, key = lambda x: x["short_name"])
        result["health_channels_external"] = sorted(health_channels_external, key = lambda x: x["short_name"])
        alive_supervisions = []
        deadline_supervisions = []
        logical_supervisions = []
        no_supervisions = []
        no_supervision_checkpoints = []
        for global_supervision in global_supervisions:
            alive_supervisions += global_supervision.get("alive_supervisions")
            deadline_supervisions += global_supervision.get("deadline_supervisions")
            logical_supervisions += global_supervision.get("logical_supervisions")
            no_supervisions += global_supervision.get("no_supervisions")
            no_supervision_checkpoints += global_supervision.get("no_supervision_checkpoints")
        result["alive_supervisions"] = sorted(alive_supervisions, key = lambda x: x["short_name"])
        result["deadline_supervisions"] = sorted(deadline_supervisions, key = lambda x: x["short_name"])
        result["logical_supervisions"] = sorted(logical_supervisions, key = lambda x: x["short_name"])
        result["no_supervisions"] = sorted(no_supervisions, key = lambda x: x["short_name"])
        result["no_supervision_checkpoints"] = sorted(no_supervision_checkpoints, key = lambda x: x["short_name"])
        return result
