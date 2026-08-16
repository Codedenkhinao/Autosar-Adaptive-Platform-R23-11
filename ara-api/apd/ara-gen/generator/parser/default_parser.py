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
import os
import xml.etree.ElementTree as ET
import glob
import logging
import re
import sys
from weakref import ref
from generator.intermediate_model.platform_health_management.health_channel import HealthChannel
from generator.intermediate_model.platform_health_management.supervised_entity import SupervisedEntity
from generator.intermediate_model.platform_health_management.recovery_notification import RecoveryNotification
from generator.parser.exception_handling import handle_method_exceptions

from generator.intermediate_model.execution_management.machine import Machine
from generator.intermediate_model.execution_management.process import Process
from generator.intermediate_model.execution_management.executable import \
    Executable
from generator.intermediate_model.execution_management.component import \
    Component
from generator.intermediate_model.communication_management.service import \
    Service

from generator.intermediate_model.persistency.kvs_interface import KvsInterface

# pylint: enable=line-too-long
from generator.parser.autosar_mapping import PathError
from generator.views.machine_view import MachineView
from generator.views.process_view import ProcessView
from generator.views.component_view import ComponentView
from generator.views.model_to_view import ViewManipulations
from generator.parser.tree_helper import float_as_stripped_str, get_element, get_element_or_die, get_element_or_none, positive_int, to_list, to_str, to_nanoseconds, to_camelCase
from generator.parser.interface_builder import InterfaceBuilder
from generator.parser.network_binding_builder import NetworkBindingBuilder
from generator.parser.app_types import AppTypesParser
from generator.parser.cpp_impltypes import CppTypesParser
from generator.views.supervised_entity_view import SupervisedEntityView
from generator.parser.swcl_swp_builder import SwclSwpBuilder
from generator.parser.e2e_builder import E2eBuilder
from generator.parser.execution_manifest_builder import ExecutionManifestBuilder
from generator.parser.tsync_builder import TsyncBuilder

# Application tags
_APPL_TYPE_TREF = "APPLICATION-TYPE-TREF"
_ADAPTIVE_APPL_TYPE = "ADAPTIVE-APPLICATION-SW-COMPONENT-TYPE"

'''
    naming convention we are trying to use (especially in parameter lists):
    1) Entities from ARXMLs should have ar_ prefix
    2) Entities representing views should have _view suffix
'''

class DefaultParser(object):
    """
    Handles parsing the ARXML and providing the intermediate model that it
    represents.
    """

    def __init__(self, model, args):
        self.model = model

        self._log = logging.getLogger(__name__)

        self._args = args
        self._package_path_fallback = args.force_pkg_path_fallback
        self._generate_all = not (args.machines or args.processes or args.software_components or args.types or args.swcls or args.swps or args.generate)

        self._interface_builder = InterfaceBuilder(self.model, self._package_path_fallback)
        self._network_binding_builder = NetworkBindingBuilder(self.model)
        self._swcl_swp_builder = SwclSwpBuilder(self.model)
        self._tsync_builder = TsyncBuilder(self.model)

        self._apptype_parser = AppTypesParser(self.model)
        self._cpptype_parser = CppTypesParser(self.model, self._apptype_parser)
        self._execution_manfest = ExecutionManifestBuilder(self.model)
        


    def read_logtrace_info(self, ar_process):
        self._log.debug("Reading logging information for process {}".format(ar_process.get_fqn()))
        result = {
            "default_log_level": to_str(get_element_or_none(ar_process, "LOG-TRACE-DEFAULT-LOG-LEVEL")),
            "file_path"        : to_str(get_element_or_none(ar_process, "LOG-TRACE-FILE-PATH")),
            "log_modes"        : [],
            "process_desc"     : to_str(get_element_or_none(ar_process, "LOG-TRACE-PROCESS-DESC")),
            "process_id"       : to_str(get_element_or_none(ar_process, "LOG-TRACE-PROCESS-ID")),
        }
        result["use"] = self._get_logging_usage(ar_process)

        ar_log_modes = get_element_or_none(ar_process, "LOG-TRACE-LOG-MODES/LOG-TRACE-LOG-MODE")
        ar_log_modes = to_list(ar_log_modes)
        for ar_log_mode in ar_log_modes:
            result["log_modes"].append(ar_log_mode.text)

        return result
    
    
    def _get_supervision_checkpoints(self, ar_phm_contribution):
        self._log.info("Parsing SUPERVISION-CHECKPOINTs of PHM-CONTRIBUTION {}".format(ar_phm_contribution.get_fqn()))
        ar_supervision_checkpoints = to_list(get_element_or_none(ar_phm_contribution, "CHECKPOINTS/SUPERVISION-CHECKPOINT"))
        supervision_checkpoints = []
        for checkpoint in ar_supervision_checkpoints:
            self._log.debug("Parsing CHECKPOINT {}".format(checkpoint.SHORT_NAME))
            process = self.model.find_referable(get_element_or_die(checkpoint, "PROCESS-REF").text).get_fqn()
            short_name = get_element_or_die(checkpoint, "SHORT-NAME")
            checkpoint_id = get_element_or_die(checkpoint, "CHECKPOINT-ID")
            root_swc = self.model.find_referable(get_element_or_die(checkpoint, "PHM-CHECKPOINT-IREF/CONTEXT-ROOT-SW-COMPONENT-PROTOTYPE-REF").text)
            # get executable, root-swc, port, skip CONTEXT-COMPONENT-PROTOTYPE-REF for now
            root_swc_short_name = get_element_or_die(root_swc, "SHORT-NAME")
            executable_short_name = get_element_or_die(root_swc.getparent(), "SHORT-NAME")
            port_short_name = get_element_or_die(self.model.find_referable(get_element_or_die(checkpoint, "PHM-CHECKPOINT-IREF/CONTEXT-R-PORT-PROTOTYPE-REF").text), "SHORT-NAME")
            se_instance_specifier = '/'.join([executable_short_name.text, root_swc_short_name.text, port_short_name.text])
            checkpoint_desc = {
                "short_name": short_name,
                "path": checkpoint.get_fqn(),
                "process": process,
                "se_instance_specifier": se_instance_specifier,
                "checkpoint_id": checkpoint_id
            }
            self._log.trace("Checkpoint configuration is: {}".format(checkpoint_desc))
            supervision_checkpoints.append(checkpoint_desc)
        return supervision_checkpoints

    def _get_alive_supervisions(self, ar_supervision):
        ar_alive_supervisions = to_list(get_element_or_none(ar_supervision, "ALIVE-SUPERVISIONS/ALIVE-SUPERVISION"))
        alive_supervisions = []
        for ar_alive_supervision in ar_alive_supervisions:
            self._log.info("Parsing ALIVE-SUPERVISION {}".format(ar_alive_supervision.get_fqn()))
            alive_supervisions.append({
                "short_name": get_element_or_die(ar_alive_supervision, "SHORT-NAME"),
                "path": ar_alive_supervision.get_fqn(),
                "alive_reference_cycle": get_element_or_die(ar_alive_supervision, "ALIVE-REFERENCE-CYCLE"),
                "checkpoint": self.model.find_referable(get_element_or_die(ar_alive_supervision, "CHECKPOINT-REF").text).get_fqn(),
                "expected_alive_indications": get_element_or_die(ar_alive_supervision, "EXPECTED-ALIVE-INDICATIONS"),
                "max_margin": get_element_or_die(ar_alive_supervision, "MAX-MARGIN"),
                "min_margin": get_element_or_die(ar_alive_supervision, "MIN-MARGIN")
            })
            self._log.trace("ALIVE-SUPERVISION: {}".format(alive_supervisions[-1]))
        return alive_supervisions

    def _get_deadline_supervisions(self, ar_supervision):
        ar_deadline_supervisions = to_list(get_element_or_none(ar_supervision, "DEADLINE-SUPERVISIONS/DEADLINE-SUPERVISION"))
        deadline_supervisions = []
        for ar_deadline_supervision in ar_deadline_supervisions:
            self._log.info("Parsing DEADLINE-SUPERVISION {}".format(ar_deadline_supervision.get_fqn()))
            ar_checkpoint_transition = self.model.find_referable(get_element_or_die(ar_deadline_supervision, "CHECKPOINT-TRANSITION-REF").text)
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
            self._log.trace("DEADLINE-SUPERVISION: {}".format(deadline_supervisions[-1]))
        return deadline_supervisions

    def _get_logical_supervisions(self, ar_supervision):
        ar_logical_supervisions = to_list(get_element_or_none(ar_supervision, "LOGICAL-SUPERVISIONS/LOGICAL-SUPERVISION"))
        logical_supervisions = []
        for ar_logical_supervision in ar_logical_supervisions:
            self._log.info("Parsing LOGICAL-SUPERVISION {}".format(ar_logical_supervision.get_fqn()))
            ar_initial_checkpoint_refs = to_list(get_element_or_die(ar_logical_supervision, "INITIAL-CHECKPOINT-REFS/INITIAL-CHECKPOINT-REF")) # constr_1736
            initial_checkpoints = []
            for ar_initial_checkpoint_ref in ar_initial_checkpoint_refs:
                ar_initial_checkpoint = self.model.find_referable(ar_initial_checkpoint_ref.text)
                initial_checkpoints.append({"short_name": get_element_or_die(ar_initial_checkpoint, "SHORT-NAME"), "path": ar_initial_checkpoint.get_fqn()}) # constr_1737
            ar_final_checkpoint_refs = to_list(get_element_or_die(ar_logical_supervision, "FINAL-CHECKPOINT-REFS/FINAL-CHECKPOINT-REF"))
            final_checkpoints = []
            for ar_final_checkpoint_ref in ar_final_checkpoint_refs:
                ar_final_checkpoint = self.model.find_referable(ar_final_checkpoint_ref.text)
                final_checkpoints.append({"short_name": get_element_or_die(ar_final_checkpoint, "SHORT-NAME"), "path": ar_final_checkpoint.get_fqn()})
            ar_transition_refs = to_list(get_element_or_die(ar_logical_supervision, "TRANSITION-REFS/TRANSITION-REF")) # constr_1740
            transitions = []
            for ar_transition_ref in ar_transition_refs:
                ar_transition = self.model.find_referable(ar_transition_ref.text)
                ar_transition_source = self.model.find_referable(get_element_or_die(ar_transition, "SOURCE-REF").text)
                ar_transition_target = self.model.find_referable(get_element_or_die(ar_transition, "TARGET-REF").text)
                transitions.append({
                    "transition_source": ar_transition_source.get_fqn(),
                    "transition_target": ar_transition_target.get_fqn()
                })
                self._log.trace("Transition found: {}".format(transitions[-1]))
            logical_supervisions.append({
                "short_name": get_element_or_die(ar_logical_supervision, "SHORT-NAME"),
                "path": ar_logical_supervision.get_fqn(),
                "initial_checkpoints": initial_checkpoints,
                "final_checkpoints": final_checkpoints,
                "transitions": transitions
            })
            self._log.trace("LOGICAL-SUPERVISION found: {}".format(logical_supervisions[-1]))
        return logical_supervisions

    def _get_all_phm_contributions(self, ar_machine):
        self._log.info("Looking for PHM-CONTRIBUTIONs for {}".format(ar_machine.get_fqn()))
        phm_contributions = []
        ar_phm_contributions_to_machine_mappings = self.model.find_elements_of_type("PHM-CONTRIBUTION-TO-MACHINE-MAPPING", MACHINE_REF=ar_machine.get_fqn())
        if ar_phm_contributions_to_machine_mappings:
            for mapping in ar_phm_contributions_to_machine_mappings:
                ar_phm_contribution_refs = to_list(get_element_or_die(mapping, "PHM-CONTRIBUTION-REFS/PHM-CONTRIBUTION-REF"))
                for ar_phm_contribution_ref in ar_phm_contribution_refs:
                    try:
                        ar_phm_contribution = self.model.find_referable(ar_phm_contribution_ref.text)
                        self._log.debug("Found PHM-CONTRIBUTION {}".format(ar_phm_contribution_ref.text))
                    except PathError:
                        self._log.warning("PHM-CONTRIBUTION Ref {} used in machine {} is not found! Mapping will be ignored.".
                                          format(ar_phm_contribution_ref.PHM_CONTRIBUTION_REF, ar_machine))
                        continue

                    phm_contributions.append(ar_phm_contribution)
        return phm_contributions

    def _get_local_supervisions(self, ar_phm_contribution):
        local_supervisions = []
        ar_local_supervisions = to_list(get_element_or_none(ar_phm_contribution, "LOCAL-SUPERVISIONS/LOCAL-SUPERVISION"))
        for ar_local_supervision in ar_local_supervisions:
            self._log.info("Parsing LOCAL-SUPERVISION {}".format(ar_local_supervision.get_fqn()))
            alive_supervisions = self._get_alive_supervisions(ar_local_supervision)
            deadline_supervisions = self._get_deadline_supervisions(ar_local_supervision)
            logical_supervisions = self._get_logical_supervisions(ar_local_supervision)
            transitions = []
            ar_transitions = to_list(get_element_or_none(ar_local_supervision, "TRANSITIONS/CHECKPOINT-TRANSITION"))
            for ar_transition in ar_transitions:
              transitions.append({
                  "source": get_element_or_die(ar_transition, "SOURCE-REF").text,
                  "target": get_element_or_die(ar_transition, "TARGET-REF").text
              })
            local_supervisions.append({
                "short_name": get_element_or_die(ar_local_supervision, "SHORT-NAME"),
                "path": ar_local_supervision.get_fqn(),
                "alive_supervisions": alive_supervisions,
                "deadline_supervisions": deadline_supervisions,
                "failed_supervision_cycles_tolerance": get_element_or_none(ar_local_supervision, "FAILED-SUPERVISION-CYCLES-TOLERANCE"),
                "logical_supervisions": logical_supervisions,
                "transitions": transitions
            })
        return local_supervisions

    def _get_global_supervisions(self, ar_phm_contribution):
        self._log.debug("Checking for GLOBAL-SUPERVISIONs in PHM-CONTRIBUTION {}".format(ar_phm_contribution.get_fqn()))
        global_supervisions = []
        ar_global_supervisions = to_list(get_element_or_none(ar_phm_contribution, "GLOBAL-SUPERVISIONS/GLOBAL-SUPERVISION"))
        for ar_global_supervision in ar_global_supervisions:
            self._log.info("Parsing GLOBAL-SUPERVISION {}".format(ar_global_supervision.get_fqn()))
            global_supervision_short_name = get_element_or_die(ar_global_supervision, "SHORT-NAME")
            expired_supervision_cycles_tolerance = get_element_or_die(ar_global_supervision, "EXPIRED-SUPERVISION-CYCLES-TOLERANCE")
            supervision_cycle = get_element_or_die(ar_global_supervision, "SUPERVISION-CYCLE")
            local_supervision_refs = to_list(get_element_or_die(ar_global_supervision, "LOCAL-SUPERVISION-REFS/LOCAL-SUPERVISION-REF")) # constr_1738
            local_supervisions = [local_supervision_ref.text for local_supervision_ref in local_supervision_refs]
            global_supervisions.append({
              "short_name": global_supervision_short_name,
              "expired_supervision_cycles_tolerance": expired_supervision_cycles_tolerance,
              "local_supervisions": local_supervisions,
              "supervision_cycle": supervision_cycle
            })
            self._log.trace("GLOBAL-SUPERVISION found: {}".format(global_supervisions[-1]))
        return global_supervisions

    def _get_health_channel_external_status(self, ar_health_channels):
        health_channels_external_status = []
        for ar_health_channel in ar_health_channels:
            self._log.info("Parsing HealthChannel {} for status.".format(ar_health_channel.SHORT_NAME))
            ar_health_channel_interface_ref = get_element_or_die(ar_health_channel, "HEALTH-CHANNEL-IREF/TARGET-HEALTH-CHANNEL-REF")
            ar_notified_statuses = to_list(get_element_or_none(ar_health_channel, "NOTIFIED-STATUSS/HEALTH-CHANNEL-EXTERNAL-REPORTED-STATUS"))
            notified_statuses = []
            for ar_notified_status in ar_notified_statuses:
                notified_statuses.append({
                    "id": ar_notified_status.STATUS_ID,
                    "status": get_element_or_die(ar_notified_status, "STATUS-REF").text
                })
                self._log.trace("NOTIFIED-STATUS found: {}".format(notified_statuses[-1]))
            process_ref = get_element_or_die(ar_health_channel, "PROCESS-REF")
            health_channels_external_status.append({
                "short_name": ar_health_channel.SHORT_NAME,
                "health_channel": ar_health_channel_interface_ref.text,
                "notified_status": notified_statuses,
                "process": process_ref.text
            })
            self._log.trace("HEALTH-CHANNEL-EXTERNAL-STATUS found: {}".format(health_channels_external_status[-1]))
        return health_channels_external_status

    def _get_health_channels_supervision(self, ar_health_channels):
        health_channels_supervision = []
        for ar_health_channel in ar_health_channels:
            self._log.info("Parsing HEALTH-CHANNEL {}".format(ar_health_channel.get_fqn()))
            global_supervision_ref = get_element_or_die(ar_health_channel, "SUPERVISION-REF")
            recovery_notif_refs = to_list(get_element_or_die(ar_health_channel, "RECOVERY-NOTIFICATION-REFS/RECOVERY-NOTIFICATION-REF"))

            recovery_notifications = []
            for recovery_notif_ref in recovery_notif_refs:
                recovery_notif = self.model.find_referable(recovery_notif_ref.text)
                recovery_notif_timeout = get_element_or_die(recovery_notif, "RECOVERY-NOTIFICATION-TIMEOUT")
                recovery_notif_to_port_map = self.model.find_elements_of_type("RECOVERY-NOTIFICATION-TO-P-PORT-PROTOTYPE-MAPPING", RECOVERY_NOTIFICATION_REF=recovery_notif.get_fqn())
                process = None
                if (len(recovery_notif_to_port_map) != 1):
                    self._log.debug("RecoveryNotification '{0}' is mapped to more than one PortPrototype, which is not supported!".format(recovery_notif.get_fqn()))
                else:
                    process = get_element_or_die(recovery_notif_to_port_map[0], "PROCESS-REF")
                    root_swc = self.model.find_referable(get_element_or_die(recovery_notif_to_port_map[0], "RECOVERY-ACTION-IREF/CONTEXT-ROOT-SW-COMPONENT-PROTOTYPE-REF").text)
                    # get executable, root-swc, port, skip CONTEXT-COMPONENT-PROTOTYPE-REF for now
                    root_swc_short_name = get_element_or_die(root_swc, "SHORT-NAME")
                    executable_short_name = get_element_or_die(root_swc.getparent(), "SHORT-NAME")
                    port_short_name = get_element_or_die(self.model.find_referable(get_element_or_die(recovery_notif_to_port_map[0], "RECOVERY-ACTION-IREF/TARGET-P-PORT-PROTOTYPE-REF").text), "SHORT-NAME")
                    recovery_port_instance_specifier = '/'.join([executable_short_name.text, root_swc_short_name.text, port_short_name.text])
                recovery_notifications.append({
                    "path": recovery_notif.get_fqn(),
                    "notification_timeout": recovery_notif_timeout,
                    "recovery_port_instance_specifier": recovery_port_instance_specifier,
                    "process": process.text
                })

            health_channels_supervision.append({
              "short_name": ar_health_channel.SHORT_NAME,
              "global_supervision": global_supervision_ref.text,
              "recovery_notifications": recovery_notifications
            })
            self._log.trace("HEALTH-CHANNEL-SUPERVISION found: {}".format(health_channels_supervision[-1]))
        return health_channels_supervision

    
    def read_phm_config(self, ar_machine):
        self._log.info("Parsing PHM config for Machine {}".format(ar_machine.get_fqn()))
        result = {}
        supervision_checkpoints = []
        global_supervisions = []
        local_supervisions = []
        health_channels_supervision = []
        health_channels_external = []
        ar_phm_contributions = self._get_all_phm_contributions(ar_machine)
        if ar_phm_contributions:
            result["version"] = 49
            for ar_phm_contribution in ar_phm_contributions:
                supervision_checkpoints = supervision_checkpoints + self._get_supervision_checkpoints(ar_phm_contribution)
                global_supervisions += self._get_global_supervisions(ar_phm_contribution)
                local_supervisions += self._get_local_supervisions(ar_phm_contribution)
                ar_health_channels_external = to_list(get_element_or_none(ar_phm_contribution, "HEALTH-CHANNELS/HEALTH-CHANNEL-EXTERNAL-STATUS"))
                ar_health_channels_global_supervision = to_list(get_element_or_none(ar_phm_contribution, "HEALTH-CHANNELS/HEALTH-CHANNEL-SUPERVISION"))
                health_channels_supervision += self._get_health_channels_supervision(ar_health_channels_global_supervision)
                health_channels_external += self._get_health_channel_external_status(ar_health_channels_external)
        result["supervision_checkpoints"] = sorted(supervision_checkpoints, key = lambda x: x["port_short_name"])
        result["global_supervisions"] = sorted(global_supervisions, key = lambda x: x["short_name"])
        result["local_supervisions"] = sorted(local_supervisions, key = lambda x: x["short_name"])
        result["health_channels_supervision"] = sorted(health_channels_supervision, key = lambda x: x["short_name"])
        result["health_channels_external"] = sorted(health_channels_external, key = lambda x: x["short_name"])
        alive_supervisions = []
        deadline_supervisions = []
        logical_supervisions = []
        for local_supervision in local_supervisions:
            alive_supervisions += local_supervision.get("alive_supervisions")
            deadline_supervisions += local_supervision.get("deadline_supervisions")
            logical_supervisions += local_supervision.get("logical_supervisions")
        result["alive_supervisions"] = sorted(alive_supervisions, key = lambda x: x["short_name"])
        result["deadline_supervisions"] = sorted(deadline_supervisions, key = lambda x: x["short_name"])
        result["logical_supervisions"] = sorted(logical_supervisions, key = lambda x: x["short_name"])

        self._log.info("Parsing PHM config for Machine {} finished.".format(ar_machine))
        return result

    def _check_off_state_or_die(self, fg):
        hasOffState = any(state["state_name"] == "Off" for state in fg)
        if not hasOffState:
            raise RuntimeError("FunctionGroup {} missing mandatory Off state.".format(fg))

    def _check_mandatory_machine_states_or_die(self, fg):
        self._log.trace("Checking whether MachineFG has the mandatory states configured.")
        hasStartupState = any(state["state_name"] == "Startup" for state in fg)
        hasShutdownState = any(state["state_name"] == "Shutdown" for state in fg)
        hasRestartState = any(state["state_name"] == "Restart" for state in fg)
        if not (hasStartupState and hasShutdownState and hasRestartState):
            raise RuntimeError("MachineFG missing at least one mandatory state.")

    def _read_machine_states(self, ar_machine):
        result = {}
        fg_states = {}
        machine_states = []
        self._log.debug("Reading the FunctionGroups and states for Machine {}".format(ar_machine.get_fqn()))
        ar_function_groups = get_element_or_none(ar_machine, "FUNCTION-GROUPS/MODE-DECLARATION-GROUP-PROTOTYPE")
        ar_function_groups = to_list(ar_function_groups)
        for ar_function_group in ar_function_groups:
            fg_fqn = ar_function_group.get_fqn()
            self._log.trace("Found FunctionGroup {} on Machine {}".format(fg_fqn, ar_machine.SHORT_NAME))
            ar_mode_declaration_group_ref = get_element_or_none(ar_function_group, "TYPE-TREF")
            if ar_mode_declaration_group_ref:
                ar_mode_declaration_group = self.model.find_referable(ar_mode_declaration_group_ref.text)
                mode_group = ar_mode_declaration_group.SHORT_NAME
                ar_mode_declarations = get_element_or_none(ar_mode_declaration_group, "MODE-DECLARATIONS/MODE-DECLARATION")
                ar_mode_declarations = to_list(ar_mode_declarations)
                for ar_mode_declaration in ar_mode_declarations:
                    mode_name = ar_mode_declaration.SHORT_NAME
                    mode_description = {"state_name": mode_name, "timeout": None}
                    if mode_group == "MachineState":
                        machine_states.append(mode_description)
                    else:
                        if fg_fqn in fg_states:
                            fg_states[fg_fqn].append(mode_description)
                        else:
                            fg_states[fg_fqn] = [mode_description]

        if machine_states:
            self._check_mandatory_machine_states_or_die(machine_states)
            self._log.debug("Checking whether MachineFG has mandatory Off state configured.")
            self._check_off_state_or_die(machine_states)

        for group in fg_states:
            self._log.debug("Checking whether {} has mandatory Off state configured.".format(group))
            self._check_off_state_or_die(fg_states[group])

        result["machine_states"] = sorted(machine_states, key = lambda x: x["state_name"])
        flat_fg_states = []
        for (key, value) in fg_states.items():
            value.sort(key = lambda x: x["state_name"])
            flat_fg_states.append({"function_group": key, "states": value})
        result["fg_states"] = sorted(flat_fg_states, key = lambda x: x["function_group"])

        return result

    def _get_ucm_identifier(self, ar_machine):
        return get_element_or_none(ar_machine, "MODULE-INSTANTIATIONS/UCM-MODULE-INSTANTIATION/IDENTIFIER")

    def read_machine_config(self, ar_machine):
        self._log.info("Parsing Machine configuration for Machine {}".format(ar_machine.get_fqn()))
        result = {}
        ar_default_timeout = get_element_or_none(ar_machine, "DEFAULT-APPLICATION-TIMEOUT")
        result["default"] = self._execution_manfest.read_timeout(ar_default_timeout)
        if result["default"] is not None and result["default"]["enter_timeout_ns"] is not None:
            # @uptrace{constr_3394}
            self._log.warn("Dropping default application enter timeout as constr_3394 forbids it.")
            result["default"]["enter_timeout_ns"] = None

        self._log.trace("Checking whether there are machine specific environment variables for Machine {}".format(ar_machine.SHORT_NAME))
        environment_variables = []
        environment_variables = self._execution_manfest._read_env_variables(ar_machine)
        result["environment_vars"] = sorted(environment_variables, key = lambda x: x["var_name"])

        # deviation to constr_10171 as most of our models do not yet contain processor modeling.
        self._log.debug("Parsing Processor configuration for Machine {}".format(ar_machine.SHORT_NAME))
        ar_processors = to_list(get_element_or_none(ar_machine, "PROCESSORS/PROCESSOR"))
        processors = []
        for ar_processor in ar_processors:
            # @uptrace{constr_10172}
            ar_processor_cores = to_list(get_element_or_die(ar_processor, "CORES/PROCESSOR-CORE"))
            # @uptrace{constr_10173}
            processor_core_ids = [get_element_or_die(ar_processor_core, "CORE-ID") for ar_processor_core in ar_processor_cores]
            processors.append({
              "name": get_element_or_die(ar_processor, "SHORT-NAME"),
              "cores": processor_core_ids
            })
            self._log.trace("Found Processor: {}".format(processors[-1]))
        result["processors"] = sorted(processors, key = lambda x : x["name"])

        self._log.debug("Checking available ResourceGroups on Machine {}".format(ar_machine.SHORT_NAME))
        resource_groups = []
        ar_os_instantiations = get_element_or_none(ar_machine, "MODULE-INSTANTIATIONS/OS-MODULE-INSTANTIATION")
        ar_os_instantiations = to_list(ar_os_instantiations)
        for ar_os_instantiation in ar_os_instantiations:
            ar_resource_groups = get_element_or_none(ar_os_instantiation, "RESOURCE-GROUPS/RESOURCE-GROUP")
            ar_resource_groups = to_list(ar_resource_groups)
            for ar_resource_group in ar_resource_groups:
                resource_groups.append({
                    "name": ar_resource_group.SHORT_NAME,
                    "cpu_usage": ar_resource_group.CPU_USAGE,
                    "mem_usage": ar_resource_group.MEM_USAGE
                })
                self._log.trace("RESOURCE-GROUP found: {}".format(resource_groups[-1]))

        result["resource_groups"] = sorted(resource_groups, key = lambda x: x["name"])
        ucm_identifier = self._get_ucm_identifier(ar_machine)
        result["ucm_identifier"] = to_str(ucm_identifier)

        result["trusted_platform_executable_launch_behavior"] = to_str(get_element_or_none(ar_machine, "TRUSTED-PLATFORM-EXECUTABLE-LAUNCH-BEHAVIOR"))

        result.update(self._read_machine_states(ar_machine))

        return result


    def get_machine_processes(self, ar_machine):
        """Get the processes contained in a ar_machine"""
        ar_processes = []
        self._log.debug("Getting the processes of Machine {}".format(ar_machine.get_fqn()))

        # Get the Process To Machine Mapping.
        proc_to_machine_mappings = self.model.find_elements_of_type("PROCESS-TO-MACHINE-MAPPING", MACHINE_REF=ar_machine.get_fqn())

        # If Process To Machine Mapping is given as Input.
        if proc_to_machine_mappings:
            for mapping in proc_to_machine_mappings:
                try:
                    ar_process = self.model.find_referable(mapping.PROCESS_REF)
                except PathError:
                    self._log.warning("PROCESS Ref {} used in machine {} is not found! Mapping will be ignored".
                                      format(mapping.PROCESS_REF, ar_machine))
                    continue

                ar_processes.append(ar_process)

        processes = [Process(fqn=ar_process.get_fqn(),
                             executable=self.get_executable(ar_process),
                             em_info=self._execution_manfest.read_em_info(ar_process),
                             logtrace_info=self.read_logtrace_info(ar_process),
                             si_mappings=self.read_si_mappings(ar_process),
                             s2s_mappings=self.read_s2s_mappings(ar_process),
                             persistency_mappings=self.read_persistency_mappings(ar_process),
                             e2e_event_protection_props=self.get_e2e_event_protection_props())
                     for ar_process in ar_processes]

        if not processes:
            self._log.warning("No processes found for the Machine {}".format(ar_machine))
        else:
            self._log.debug("Processes {} are found for Machine {}".format(processes, ar_machine))

        return processes

    def get_processes(self, processes_list):
        ar_processes = self.model.find_elements_of_type('PROCESS')
        processes = []
        for ar_process in ar_processes:
            self._log.info("Found Process {}".format(ar_process.get_fqn()))
            proc_to_machine_mappings = to_list(self.model.find_elements_of_type("PROCESS-TO-MACHINE-MAPPING", PROCESS_REF=ar_process.get_fqn()))
            # @uptrace{constr_5004}
            assert len(proc_to_machine_mappings) == 1, "Violation of constr_5004: {} shall be mapped by a ProcessToMachineMapping to one Machine".format(ar_process)
            fqn = ar_process.get_fqn()
            if fqn in processes_list:
                self._log.debug("Parsing configuration of Process {}".format(fqn))
                processes.append(
                    Process(
                        fqn,
                        executable=self.get_executable(ar_process),
                        em_info = self._execution_manfest.read_em_info(ar_process),
                        logtrace_info=self.read_logtrace_info(ar_process),
                        si_mappings=self.read_si_mappings(ar_process),
                        s2s_mappings=self.read_s2s_mappings(ar_process),
                        persistency_mappings=self.read_persistency_mappings(ar_process),
                        e2e_event_protection_props=self.get_e2e_event_protection_props()
                    )
                )
        return processes

    def get_e2e_event_protection_props(self):
        return E2eBuilder.get_e2e_provided_si_deployment(self)

    def _parse_namespaces(self, namespaces):
        symbol_props = namespaces.find_elements_of_type("SYMBOL-PROPS")
        namespace_list = []

        for symbol_prop in symbol_props:
            if symbol_prop.SYMBOL:
                namespace_list.append(symbol_prop.SYMBOL)
            else:
                namespace_list.append(symbol_prop.SHORT_NAME)
        return [x.lower() for x in namespace_list]


    def _get_namespaces(self, supervised_entity_interface):
        self._log.debug("Parsing namespaces for SUPVERISED-ENTITIY-INTERFACE {}".format(supervised_entity_interface.get_fqn()))
        fixed_namespaces = ["ara", "phm", "supervised_entities"]
        if hasattr(supervised_entity_interface, 'NAMESPACES'):
            namespaces = supervised_entity_interface.NAMESPACES
            if namespaces is not None:
                namespace_list = self._parse_namespaces(namespaces)
        return fixed_namespaces + namespace_list

    def _get_recover_notification_namespaces(self, recovery_notification_interface):
        self._log.debug("Parsing namespaces for PHM-SUPERVISION-RECOVERY-NOTIFICATION-INTERFACE {}".format(recovery_notification_interface.get_fqn()))
        fixed_namespaces = ["ara", "phm", "recovery_notifications"]
        if hasattr(recovery_notification_interface, 'NAMESPACES'):
            namespaces = recovery_notification_interface.NAMESPACES
            if namespaces is not None:
                namespace_list = self._parse_namespaces(namespaces)
        return fixed_namespaces + namespace_list

    def  _get_health_channel_namespaces(self, health_channel_interface):
        self._log.debug("Parsing namespaces for HEALTH-CHANNEL-INTERFACE {}".format(health_channel_interface.get_fqn()))
        fixed_namespaces = ["ara", "phm", "health_channels"]
        if hasattr(health_channel_interface, 'NAMESPACES'):
            namespaces = health_channel_interface.NAMESPACES
            if namespaces is not None:
                namespace_list = self._parse_namespaces(namespaces)
        return fixed_namespaces + namespace_list


    def _get_checkpoints(self, supervised_entity_interface):
        self._log.debug("Getting the Checkpoints of SUPVERISED-ENTITIY-INTERFACE {}".format(supervised_entity_interface.get_fqn()))
        result = []
        ar_checkpoints = to_list(get_element_or_none(supervised_entity_interface, "CHECKPOINTS/PHM-CHECKPOINT"))
        for ar_checkpoint in ar_checkpoints:
            checkpoint = {"shortName": ar_checkpoint.SHORT_NAME, "initializer": ar_checkpoint.CHECKPOINT_ID}
            result.append(checkpoint)
        return result

    def _get_health_channel_status(self, health_channel_interface):
        self._log.debug("Getting the HEALTH-CHANNEL-STATUS of HEALTH-CHANNEL-INTERFACE {}".format(health_channel_interface.get_fqn()))
        result = []
        ar_health_channel_statuses = to_list(get_element_or_none(health_channel_interface, "STATUSS/PHM-HEALTH-CHANNEL-STATUS"))
        for ar_health_channel_status in ar_health_channel_statuses:
            result.append({
              "shortName": ar_health_channel_status.SHORT_NAME,
              "initializer": ar_health_channel_status.STATUS_ID,
              "trigger_recovery_notification": ar_health_channel_status.TRIGGERS_RECOVERY_NOTIFICATION
            })
        return result

    def get_types(self, types_list):
        ar_types = self.model.find_elements_of_type('STD-CPP-IMPLEMENTATION-DATA-TYPE')
        types = []
        for ar_type in ar_types:
            self._log.info("Found Type {}".format(ar_type.get_fqn()))
            fqn = ar_type.get_fqn()
            if fqn in types_list:
                types.append(self._cpptype_parser.get_cpp_type(ar_type))

        required_subelements = self._cpptype_parser.get_and_reset_required_types()
        while required_subelements:
            for subelement in required_subelements:
                if subelement not in types_list:
                    types.append(self._cpptype_parser.get_cpp_type(subelement))
            required_subelements = self._cpptype_parser.get_and_reset_required_types()

        return types

    def _make_service_by_instance(self, ar_si_fqn, deployment_builder):
        self._log.debug("Constructing Service from SERVICE-INSTANCE {}".format(ar_si_fqn))
        ar_si = self.model.find_referable(ar_si_fqn)
        ar_depl = self.model.find_referable(ar_si.SERVICE_INTERFACE_DEPLOYMENT_REF)
        ar_interface = self.model.find_referable(ar_depl.SERVICE_INTERFACE_REF)
        service = Service(ar_interface.get_fqn())
        self._interface_builder.populate_interface(ar_interface, service)
        deployment = deployment_builder(ar_depl, ar_si)
        self._network_binding_builder.populate_deployment(service, deployment)
        service.service_deployment = deployment
        return service

    def get_provided_service_by_instance(self, ar_si_fqn):
        return self._make_service_by_instance(ar_si_fqn, self._network_binding_builder.make_provided_deployment)

    def get_required_service_by_instance(self, ar_si_fqn):
        return self._make_service_by_instance(ar_si_fqn, self._network_binding_builder.make_required_deployment)

    def read_si_mappings(self, ar_process):
        si_mappings = self._network_binding_builder.get_si_mappings_from_ar_process(ar_process)
        for mapping in si_mappings['provided']:
            mapping['service'] = self.get_provided_service_by_instance(mapping['si_fqn'])
        for mapping in si_mappings['required']:
            mapping['service'] = self.get_required_service_by_instance(mapping['si_fqn'])
        return si_mappings

    def read_s2s_mappings(self, ar_process):
        self._log.info("Reading the s2s information for Process {} finished.".format(ar_process.SHORT_NAME))
        s2s_mappings = self._network_binding_builder.get_s2s_mappings_from_ar_process(ar_process)
        return s2s_mappings

    def read_persistency_mappings(self, ar_process):
        return {
            "kvs": self._read_persistency_kvs_mappings(ar_process),
            "file": self._read_persistency_file_mappings(ar_process),
        }

    def _read_persistency_redundancy(self, ar_storage):
        self._log.debug("Reading the redundancy information from Storage {}".format(ar_storage.get_fqn()))
        ar_redundancy_mns = get_element_or_none(ar_storage, "REDUNDANCY-HANDLINGS/PERSISTENCY-REDUNDANCY-M-OUT-OF-N")
        ar_redundancy_mns = to_list(ar_redundancy_mns)
        redundancy_mn = []
        for ar_redundancy_mn in ar_redundancy_mns:
            redundancy_mn.append(
            {
                "M": to_str(get_element_or_die(ar_redundancy_mn, "M")),
                "N": to_str(get_element_or_die(ar_redundancy_mn, "N")),
            })

        ar_redundancy_crcs = get_element_or_none(ar_storage, "REDUNDANCY-HANDLINGS/PERSISTENCY-REDUNDANCY-CRC")
        ar_redundancy_crcs = to_list(ar_redundancy_crcs)
        redundancy_crc = []
        for ar_redundancy_crc in ar_redundancy_crcs:
            redundancy_crc.append(
            {
                "algorithm_family": to_str(get_element_or_die(ar_redundancy_crc, "ALGORITHM-FAMILY")),
                "length": to_str(get_element_or_die(ar_redundancy_crc, "LENGTH")),
            })

        return {
            "redundancy_m_out_of_n": redundancy_mn,
            "redundancy_crc": redundancy_crc,
        }

    def _read_persistency_kvs_mappings(self, ar_process):
        self._log.debug("Reading the KEY-VALUE-STORAGE mappings for Process {}".format(ar_process.SHORT_NAME))
        result = []

        ar_mappings = self.model.find_elements_of_type(
            'PERSISTENCY-PORT-PROTOTYPE-TO-KEY-VALUE-DATABASE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())

        for ar_mapping in ar_mappings:
            self._log.trace("Parsing PERSISTENCY-PORT-PROTOTYPE-TO-KEY-VALUE-STORAGE-MAPPING {}"
                            .format(ar_mapping.SHORT_NAME))
            ar_kvs_ref = get_element_or_die(ar_mapping, "KEY-VALUE-STORAGE-REF")
            ar_kvs = self.model.find_referable(ar_kvs_ref.text)
            self._log.trace("Found KEY-VALUE-STORAGE {}".format(ar_kvs.get_fqn()))
            ar_port_ref = get_element_or_die(ar_mapping, "PORT-PROTOTYPE-IREF/TARGET-PORT-PROTOTYPE-REF")

            redundancy_info = self._read_persistency_redundancy(ar_kvs)
            key_value_pairs = self._read_persistency_key_value_initial_value(ar_kvs)

            result.append(
                {
                    "instance_specifier": self._network_binding_builder.get_instance_specifier(ar_mapping),
                    "port_type_raw": ar_port_ref.get("DEST"),
                    "key_value_database": {
                        "fqn": ar_kvs.get_fqn(),
                        "uri": to_str(get_element_or_die(ar_kvs, "URI")),
                        "strategy": to_str(get_element_or_none(ar_kvs, "UPDATE-STRATEGY")),
                        "redundancy_handlings": redundancy_info,
                        "key_value_pairs": key_value_pairs
                    },
                }
            )

        self._log.trace("Reading the KEY-VALUE-STORAGE mappings for Process {} finished.".format(ar_process.SHORT_NAME))

        return result
    
    def _read_persistency_key_value_initial_value(self, ar_storage):
        self._log.debug("Reading key-value pairs information from Storage {}".format(ar_storage.get_fqn()))
        
        ar_key_value_pairs = get_element_or_none(ar_storage, "KEY-VALUE-PAIRS/PERSISTENCY-KEY-VALUE-PAIR")
        ar_key_value_pairs = to_list(ar_key_value_pairs)
        
        key_value_pairs = []
        for ar_key_value_pair in ar_key_value_pairs:
            update_strategy = to_str(get_element_or_die(ar_key_value_pair, "UPDATE-STRATEGY"))
            numerical_element = get_element_or_none(ar_key_value_pair, "INIT-VALUE/NUMERICAL-VALUE-SPECIFICATION/VALUE")
            numerical_value = to_str(numerical_element)
            text_element = get_element_or_none(ar_key_value_pair, "INIT-VALUE/TEXT-VALUE-SPECIFICATION/VALUE")
            text_value = to_str(text_element)
            value_data_type = to_str(get_element_or_none(ar_key_value_pair, "VALUE-DATA-TYPE-REF")).split("/")[-1]
            value_specification = ""
            if text_value != "":
                init_value = text_value
                value_specification = "TEXT-VALUE-SPECIFICATION"
            elif numerical_value != "":
                init_value = numerical_value
                value_specification = "NUMERICAL-VALUE-SPECIFICATION"
            else:
                init_value = None
                value_specification = ""
            
            key_value_pairs.append({
                "name": get_element_or_none(ar_key_value_pair, "SHORT-NAME"),
                "strategy": update_strategy,
                "init_value": init_value,
                "value_specification": value_specification,
                "value_data_type": value_data_type
            })
        return key_value_pairs


    def _read_persistency_file_mappings(self, ar_process):
        self._log.debug("Reading the FILE-STORAGE mappings for Process {}.".format(ar_process.SHORT_NAME))
        result = []

        ar_mappings = self.model.find_elements_of_type(
            'PERSISTENCY-PORT-PROTOTYPE-TO-FILE-ARRAY-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())

        for ar_mapping in ar_mappings:
            self._log.trace("Parsing PERSISTENCY-PORT-PROTOTYPE-TO-FILE-STORAGE-MAPPING {}"
                            .format(ar_mapping.SHORT_NAME))
            ar_filearray_ref = get_element_or_die(ar_mapping, "PERSISTENCY-FILE-ARRAY-REF")
            ar_filearray = self.model.find_referable(ar_filearray_ref.text)
            self._log.trace("Found FILE-STORAGE {}".format(ar_filearray.get_fqn()))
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

        self._log.trace("Reading the FILE-STORAGE mappings finished.")

        return result


    @handle_method_exceptions(error_string_template="{exception_text}")
    def get_machine_design(self, machine):
        self._log.debug("Getting the MACHINE-DESIGN for Machine {}".format(machine.get_fqn()))
        machine_design_refs = machine.find_elements_of_type('MACHINE-DESIGN-REF',
                                                            DEST='MACHINE-DESIGN')

        if not machine_design_refs:
            self._log.error("No MachineDesignRefs found for {}!".format(machine.get_fqn()))
            return None
        elif len(machine_design_refs) > 1:
            self._log.warning("More than one MACHINE-DESIGN-REF found for {}! The first match is used".format(machine.get_fqn()))

        return self.model.find_referable(str(machine_design_refs[0]))

    @handle_method_exceptions(error_string_template="{exception_text}")
    def get_unicast_address(self, machine):
        """ Returns unicast address: ip address and network mask """
        self._log.debug("Reading the ip address and network mask for Machine {}".format(machine.SHORT_NAME))
        unicast_ref = get_element_or_die(machine,
                                  "COMMUNICATION-CONNECTORS"
                                  "/ETHERNET-COMMUNICATION-CONNECTOR"
                                  "/UNICAST-NETWORK-ENDPOINT-REF")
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

    @handle_method_exceptions(error_string_template="{exception_text}")
    def get_sd_ip(self, machine):
        """ Returns multicast (service discovery) ip address """
        multicast_sd_ref = get_element_or_none(machine,
                                       "SERVICE-DISCOVER-CONFIGS"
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

    @handle_method_exceptions(error_string_template="{exception_text}")
    def get_sd_port(self, machine):  # pylint: disable=no-self-use
        """ Returns service discovery port number """
        sd_port = get_element_or_none(machine,
                              "SERVICE-DISCOVER-CONFIGS"
                              "/SOMEIP-SERVICE-DISCOVERY"
                              "/SOMEIP-SERVICE-DISCOVERY-PORT")
        if not sd_port:
            return None
        return sd_port.text

    def _get_logging_usage(self, ar_process):
        ar_executable = self._execution_manfest._get_executable(ar_process)
        logging_behavior = to_str(get_element_or_none(ar_executable, "LOGGING-BEHAVIOR"))
        return logging_behavior == "USES-LOGGING"

    def _get_executable_ref_from_design(self, ar_process_design):
        return get_element_or_none(ar_process_design, "EXECUTABLE-REF")

    def get_executable(self, ar_process):
        """Get the executables related to a process"""
        self._log.debug("Looking for referenced Executables for Process {}.".format(ar_process.get_fqn()))
        ar_executable = self._execution_manfest._get_executable(ar_process)
        ar_process_design_ref = get_element_or_none(ar_process, "DESIGN-REF")
        if ar_process_design_ref is not None:
            ar_process_design = self.model.find_referable(ar_process_design_ref.text)
            ar_executable_ref_from_design = self._get_executable_ref_from_design(ar_process_design)
            # constr_1693: Any Executable that is referenced by a ProcessDesign
            # shall also be referenced by every Process that references the ProcessDesign.
            if ar_executable_ref_from_design is not None:
                ar_executable_from_design = self.model.find_referable(ar_executable_ref_from_design.text)
                if ar_executable_from_design is not ar_executable:
                    self._log.error("The PROCESS %s and its related PROCESS-DESIGN %s reference different executables!",
                                    ar_process, ar_process_design)

        executable = Executable(ar_process.SHORT_NAME)
        for component in self.get_components(ar_executable=ar_executable):
            self._log.debug("Adding Component {} to Executable {}".format(component, ar_executable.get_fqn()))
            executable.add_component(component)
        return executable

    def get_components(self, ar_executable=None, components_list=None):
        """Get the adaptive autosar swc(s) belonging to an executable or components specified in a list of
         components names or all if nothing is set"""
        if ar_executable is not None:
            self._log.debug("Getting the SoftwareComponents to executable {}".format(ar_executable.get_fqn()))
            ar_component_refs = ar_executable.find_elements_of_type(_APPL_TYPE_TREF, DEST=_ADAPTIVE_APPL_TYPE)
        else:
            self._log.debug("Searching for ADAPTIVE-APPLICATION-SW-COMPONENT-TYPEs in the ARXML model.")
            ar_component_refs = self.model.find_elements_of_type(_ADAPTIVE_APPL_TYPE)

        ar_components = []
        for component_ref in ar_component_refs:
            ar_component = self.model.find_referable(str(component_ref))
            if components_list is None or ar_component.get_fqn() in components_list or \
                            ar_component.SHORT_NAME in components_list:
                self._log.debug("Found SoftwareComponent {}".format(ar_component.get_fqn()))
                ar_components.append(ar_component)

        components = [Component(ar_component.SHORT_NAME, ar_component.get_fqn()) for ar_component in ar_components]
        for ar_component, component in zip(ar_components, components):
            self._log.trace("Parsing the PORTs of SoftwareComponent {}".format(ar_component.SHORT_NAME))
            ar_ports = get_element_or_none(ar_component, "PORTS")
            if ar_ports is None:
                continue
            for provided_service in self._get_provided_services(ar_ports):
                component.add_provided_service(provided_service)
            for required_service in self._get_required_services(ar_ports):
                component.add_required_service(required_service)

            for per_interface in self._get_persistency_interfaces(ar_ports):
                component.add_persistency_interface(per_interface)
            for supervised_entity_interface in self._get_supervised_entity_interfaces(ar_ports):
                component.add_supervised_entity_interface(supervised_entity_interface)
            for health_channel_interface in self._get_health_channel_interfaces(ar_ports):
                component.add_health_channel_interface(health_channel_interface)
            for recovery_notification_interface in self._get_recovery_notification_interfaces(ar_ports):
                component.add_recover_notification_interface(recovery_notification_interface)
            for sync_time_base_consumer_interface in self._tsync_builder._get_sync_time_base_consumer_interfaces(ar_ports):
                component.add_sync_tb_consumer_interface(sync_time_base_consumer_interface)
            for sync_time_base_provider_interface in self._tsync_builder._get_sync_time_base_provider_interfaces(ar_ports):
                component.add_sync_tb_provider_interface(sync_time_base_provider_interface)

        return components

    def _get_communication_connector(self, machine):
        communication_connector = get_element_or_die(machine,
                                              "COMMUNICATION-CONNECTORS"
                                              "/ETHERNET-COMMUNICATION-CONNECTOR")
        return communication_connector

    def _get_provided_services(self, ar_ports):
        """Extract provided services from ports"""
        ar_p_ports = ar_ports.find_elements_of_type('P-PORT-PROTOTYPE')
        services = list()
        for ar_port in ar_p_ports:
            self._log.debug("Extracting Provided Service from PORT {}".format(ar_port.SHORT_NAME))
            ar_provided_interface_refs = ar_port.find_elements_of_type(
                'PROVIDED-INTERFACE-TREF',
                DEST='SERVICE-INTERFACE')
            ar_provided_interfaces = [
                self.model.find_referable(str(interface_ref))
                for interface_ref in ar_provided_interface_refs]
            provided_services = [Service(str(ar_provided_interface))
                                 for ar_provided_interface in
                                 ar_provided_interfaces]
            for ar_interface, service in zip(ar_provided_interfaces,
                                             provided_services):
                self._interface_builder.populate_interface(ar_interface, service)
                service_deployments = self._network_binding_builder.get_provided_svc_deployments(
                    ar_port)
                if len(service_deployments) != 0:
                    self._log.trace("Provided Service info {}".format(service_deployments[0].provided))
                    self._network_binding_builder.populate_deployment(service, service_deployments[0])
                    service.service_deployment = service_deployments[0]
                else:
                    self._log.warning("At least one P-deployment must exist for '{}'".format(ar_port.get_fqn()))
            services.extend(provided_services)
        return services


    def _get_persistency_types(self, ar_per_interface):
        self._log.debug("Extracting Types from Persistency Interface {}".format(ar_per_interface.get_fqn()))
        types = []
        ar_dataelements = get_element_or_none(ar_per_interface, "DATA-ELEMENTS/PERSISTENCY-DATA-ELEMENT")
        ar_dataelements = to_list(ar_dataelements)
        for ar_dataelement in ar_dataelements:
            ar_type_ref = get_element_or_die(ar_dataelement, "TYPE-TREF")
            self._log.trace("Found PERSISTENCY-DATA-ELEMENT {}".format(ar_dataelement.SHORT_NAME))
            types.append(self._interface_builder.resolve_type_ref(ar_type_ref, ar_per_interface))


        ar_additional_types = get_element_or_none(ar_per_interface, "DATA-TYPE-FOR-SERIALIZATION-REFS/DATA-TYPE-FOR-SERIALIZATION-REF")
        ar_additional_types = to_list(ar_additional_types)
        for ar_additional_type in ar_additional_types:
            self._log.trace("FOUND DATA-TYPE-FOR-SERIALIZATION {}".format(ar_additional_type.text))
            types.append(self._interface_builder.resolve_type_ref(ar_additional_type, ar_per_interface))

        return types

    # @uptrace{TPS_MANI_01180}
    def _get_persistency_interfaces(self, ar_ports):
        ar_persistency_ports = ar_ports.find_elements_with_attr("DEST", "PERSISTENCY-KEY-VALUE-DATABASE-INTERFACE")
        interfaces = []
        for ar_persistency_port in ar_persistency_ports:
            self._log.debug("Found a port with PERSISTENCY-KEY-VALUE-DATABASE-INTERFACE reference {}".format(
                ar_persistency_port.text))
            ar_per_interface = self.model.find_referable(ar_persistency_port.text)
            interfaces.append(
                KvsInterface(
                    ar_per_interface.get_fqn(),
                    self._get_persistency_types(ar_per_interface)
                )
            )

        return interfaces

    def _get_supervised_entity_interfaces(self, ar_ports):
        ar_supervised_entity_ports = ar_ports.find_elements_with_attr("DEST", "PHM-SUPERVISED-ENTITY-INTERFACE")
        interfaces = []
        for ar_supervised_entity_port in ar_supervised_entity_ports:
            self._log.debug("Found a port with a PHM-SUPERVISED-ENTITY-INTERFACE {}".format(ar_supervised_entity_port.text))
            ar_supervised_entity_interface = self.model.find_referable(ar_supervised_entity_port.text)
            # get SupervisedEntity instances from port -> application SWC -> rootSWC -> executable
            ar_aa_swc = ar_supervised_entity_port.getparent().getparent().getparent()
            aa_refs = self.model.find_elements_of_type("APPLICATION-TYPE-TREF", lambda e: e.text == ar_aa_swc.get_fqn())
            se_instance_specifiers = []
            for idx, aa_ref in enumerate(aa_refs):
                root_swc_short_name = get_element_or_die(aa_ref.getparent(), "SHORT-NAME")
                exec_short_name = get_element_or_die(aa_ref.getparent().getparent(), "SHORT-NAME")
                port_short_name = get_element_or_die(ar_supervised_entity_port.getparent(), "SHORT-NAME")
                se_instance_specifiers.append(
                    {"short": "{0}_{1}".format(port_short_name, idx),
                    "path": '/'.join([exec_short_name.text, root_swc_short_name.text, port_short_name.text])
                    })
            interfaces.append(
                SupervisedEntity(
                ar_supervised_entity_interface.get_fqn(),
                self._get_namespaces(ar_supervised_entity_interface),
                self._get_checkpoints(ar_supervised_entity_interface),
                se_instance_specifiers
                )
            )
        return interfaces

    def _get_health_channel_interfaces(self, ar_ports):
        ar_health_channel_ports = ar_ports.find_elements_with_attr("DEST", "PHM-HEALTH-CHANNEL-INTERFACE")
        interfaces = []
        for ar_health_channel_port in ar_health_channel_ports:
            self._log.debug("Found a port with a PHM-HEALTH-CHANNEL-INTERFACE {}".format(ar_health_channel_port.text))
            ar_health_channel_interface = self.model.find_referable(ar_health_channel_port.text)
            interfaces.append(
                HealthChannel(
                  ar_health_channel_interface.get_fqn(),
                  self._get_health_channel_namespaces(ar_health_channel_interface),
                  self._get_health_channel_status(ar_health_channel_interface)
                )
            )
        return interfaces

    def _get_recovery_notification_interfaces(self, ar_ports):
        ar_recovery_notif_ports = ar_ports.find_elements_with_attr("DEST", "PHM-SUPERVISION-RECOVERY-NOTIFICATION-INTERFACE")
        interfaces = []
        for ar_recovery_notif_port in ar_recovery_notif_ports:
            self._log.debug("Found a port with a PHM-SUPERVISION-RECOVERY-NOTIFICATION-INTERFACE {}".format(ar_recovery_notif_port.text))
            ar_recovery_port_interface = self.model.find_referable(ar_recovery_notif_port.text)
            ar_aa_swc = ar_recovery_notif_port.getparent().getparent().getparent()
            aa_refs = self.model.find_elements_of_type("APPLICATION-TYPE-TREF", lambda e: e.text == ar_aa_swc.get_fqn())
            recovery_port_instance_specifiers = []
            for idx, aa_ref in enumerate(aa_refs):
                root_swc_short_name = get_element_or_die(aa_ref.getparent(), "SHORT-NAME")
                exec_short_name = get_element_or_die(aa_ref.getparent().getparent(), "SHORT-NAME")
                port_short_name = get_element_or_die(ar_recovery_notif_port.getparent(), "SHORT-NAME")
                recovery_port_instance_specifiers.append(
                    {"short": "{0}_{1}".format(port_short_name, idx),
                    "path": '/'.join([exec_short_name.text, root_swc_short_name.text, port_short_name.text])
                    })
            interfaces.append(
                RecoveryNotification(
                    ar_recovery_port_interface.get_fqn(),
                    self._get_recover_notification_namespaces(ar_recovery_port_interface),
                    recovery_port_instance_specifiers
                )
            )
        return interfaces

    def _get_required_services(self, ar_ports):
        """ Extract required services from ports"""
        ar_p_ports = ar_ports.find_elements_of_type('R-PORT-PROTOTYPE')
        services = list()
        for ar_port in ar_p_ports:
            self._log.debug("Extracting Required Service from PORT {}".format(ar_port.SHORT_NAME))
            ar_required_interface_refs = ar_port.find_elements_of_type(
                'REQUIRED-INTERFACE-TREF',
                DEST='SERVICE-INTERFACE')
            ar_required_interfaces = [
                self.model.find_referable(str(interface_ref))
                for interface_ref in ar_required_interface_refs]
            required_services = [Service(str(ar_required_interface))
                                 for ar_required_interface in
                                 ar_required_interfaces]
            for ar_interface, service in zip(ar_required_interfaces,
                                             required_services):
                self._interface_builder.populate_interface(ar_interface, service)
                service_deployments = self._network_binding_builder.get_required_svc_deployments(
                    ar_port)
                if len(service_deployments) != 0:
                    self._log.trace("Required Service info %s", service_deployments[0].required)
                    self._network_binding_builder.populate_deployment(service, service_deployments[0])
                    service.service_deployment = service_deployments[0]
                else:
                    self._log.warning("At least one R-deployment must exist for '{}'".format(ar_port.get_fqn()))

            services.extend(required_services)
        return services

    def _get_components_views(self, components_list=None):
        """Get a list of all components in the model wrapped in ComponentViews if no specific Components List
        is provided"""
        self._log.info("Getting all Component Views from the model.")
        components = [ComponentView(component) for component in self.get_components(components_list=components_list)]
        return components

    def _get_machines_views(self, machines_list=None):
        """Get a list of all machines in the model wrapped in MachineViews if no specific Machines List
        is provided"""
        """Get a list of all machines in the model wrapped in MachineViews"""
        self._log.info("Getting all Machine Views from the model.")
        ar_machines = self.model.find_elements_of_type('MACHINE')

        machine_views = []
        for ar_machine in ar_machines:
            machine_fqn = ar_machine.get_fqn()
            if machine_fqn in machines_list:
                machine = Machine(machine_fqn, configuration = self.read_machine_config(ar_machine), phm_config = self.read_phm_config(ar_machine), tsync_config=self._tsync_builder.read_tsync_config(ar_machine))
                processes = self.get_machine_processes(ar_machine)
                for process in processes:
                    machine.add_process(process)

                ar_machine_design = self.get_machine_design(ar_machine)
                if ar_machine_design is not None:
                    unicast_addr = self.get_unicast_address(ar_machine_design)
                    machine.ip_address = unicast_addr["ip-address"]
                    machine.network_mask = unicast_addr["netmask"]
                    machine.gateway = unicast_addr["gateway"]
                    machine.sd_address = self.get_sd_ip(ar_machine_design)
                    machine.sd_port = self.get_sd_port(ar_machine_design)

                machine_view = MachineView(machine)
                machine_views.append(machine_view)

        return machine_views

    def _get_processes_views(self, processes_list):
        self._log.info("Getting all ProcessViews from a list of Processes.")
        processes = [ProcessView(process) for process in self.get_processes(processes_list)]
        return processes


    def _get_types_views(self, types_list):
        self._log.info("Getting all Type Views from a list of Types.")
        # ignore missing TLVs because we are building types only.
        self._cpptype_parser._do_tlv_check = False
        type_views = []
        for type in self.get_types(types_list):
            type_view = ViewManipulations.convert_to_view_tree(type)
            kind = ViewManipulations.get_view_kind(type_view)

            # don't generate base types
            if kind != "basetype":
                type_views.append(type_view)

        return type_views

    def _validate_against_reference(self, list_to_validate, reference_list):
        invalid_items = []
        valid_items = []
        for item in list_to_validate:
            if item.startswith('/'):
                # fully qualified name provided
                if item in reference_list:
                    self._log.debug("item {}: validated ok".format(item))
                    valid_items += [item]
                else:
                    self._log.error("item {}: validation failed, not found".format(item))
                    invalid_items += [item]
            else:
                # partial name provided
                alternatives = [x for x in reference_list if x.endswith(item)]
                if len(alternatives) == 1:
                    self._log.debug("item {}: validated ok", alternatives[0])
                    valid_items += alternatives
                elif len(alternatives) == 0:
                    self._log.error("item {}: validation failed, not found".format(item))
                    invalid_items += [item]
                else:
                    self._log.error("item {}: validation failed, found multiple times".format(item))
                    invalid_items += [item]

        return {"invalid": invalid_items, "valid": valid_items}


    def _find_target_machines_or_abort(self, machines):
        reference = self.get_machines_fqn()
        result = self._validate_against_reference(machines, reference)
        if result["invalid"]:
            self._log.error("Generation failed for unrecognized machines {}!".format(result["invalid"]))
            sys.exit(
                "Generation failed for unrecognized machines {0}! "
                "Possible machines are {1}".format(
                    result["invalid"],
                    reference
                )
            )

        return result["valid"]


    def _find_target_sw_components_or_abort(self, sw_components):
        reference = self.get_sw_components_fqn()
        result = self._validate_against_reference(sw_components, reference)
        if result["invalid"]:
            self._log.error("Generation failed for unrecognized sw_components {}!".format(result["invalid"]))
            sys.exit(
                "Generation failed for unrecognized sw_components {0}! "
                "Possible sw_components are {1}".format(
                    result["invalid"],
                    reference
                )
            )

        return result["valid"]


    def _find_target_processes_or_abort(self, processes_list):
        reference = self.get_processes_fqn()
        result = self._validate_against_reference(processes_list, reference)
        if result["invalid"]:
            self._log.error("Generation failed for unrecognized processes %s!", result["invalid"])
            sys.exit(
                "Generation failed for unrecognized processes {0}! "
                "Possible processes are {1}".format(
                    result["invalid"],
                    reference
                )
            )

        return result["valid"]

    def _find_target_types_or_abort(self, types_list):
        reference = self.get_types_fqn()
        result = self._validate_against_reference(types_list, reference)
        if result["invalid"]:
            self._log.error("Generation failed for unrecognized types %s!", result["invalid"])
            sys.exit(
                "Generation failed for unrecognized types {0}! "
                "Possible types are {1}".format(
                    result["invalid"],
                    reference
                )
            )
        return result["valid"]

    def _find_target_swcl_or_abort(self, swcl_list):
        reference = self.get_sw_clusters_fqn()
        result = self._validate_against_reference(swcl_list, reference)
        if result["invalid"]:
            self._log.error("Generation failed for unrecognized SoftwareClusters %s!", result["invalid"])
            sys.exit(
                "Generation failed for unrecognized SoftwareCluster {0}! "
                "Possible SoftwareClusters are {1}".format(
                    result["invalid"],
                    reference
                )
            )

        return result["valid"]

    def _find_target_swp_or_abort(self, swp_list):
        reference = self.get_sw_packages_fqn()
        result = self._validate_against_reference(swp_list, reference)
        if result["invalid"]:
            self._log.error("Generation failed for unrecognized SoftwarePackages %s!", result["invalid"])
            sys.exit(
                "Generation failed for unrecognized SoftwarePackage {0}! "
                "Possible SoftwarePackages are {1}".format(
                    result["invalid"],
                    reference
                )
            )

        return result["valid"]


    def get_machines_fqn(self):
        """Get a list of all machines fqn."""
        self._log.info("Get a list of all Machine FQN.")
        ar_machines = self.model.find_elements_of_type('MACHINE')
        return [machine.get_fqn() for machine in ar_machines]

    def get_sw_clusters_fqn(self):
        """Get a list of all software clusters"""
        self._log.info("Get a list of all SoftwareCluster FQN.")
        ar_swcls = self.model.find_elements_of_type('SOFTWARE-CLUSTER')
        return [ar_swcl.get_fqn() for ar_swcl in ar_swcls ]

    def get_sw_packages_fqn(self):
        """Get a list of all software packages"""
        self._log.info("Get a list of all SoftwarePackage FQN.")
        ar_swps = self.model.find_elements_of_type('SOFTWARE-PACKAGE')
        return [ar_swp.get_fqn() for ar_swp in ar_swps ]

    def get_sw_components_fqn(self):
        """Get a list of all Software Components fqn."""
        self._log.info("Get a list of all SoftwareComponent FQN.")
        ar_sw_components = self.model.find_elements_of_type(_ADAPTIVE_APPL_TYPE)
        return [ar_sw_component.get_fqn() for ar_sw_component in ar_sw_components]

    def get_processes_fqn(self):
        self._log.info("Get a list of all Process FQN.")
        ar_processes = self.model.find_elements_of_type('PROCESS')
        return [ar_process.get_fqn() for ar_process in ar_processes]

    def get_types_fqn(self):
        self._log.info("Get a list of all Type FQN.")
        ar_types = self.model.find_elements_of_type('STD-CPP-IMPLEMENTATION-DATA-TYPE')
        return [ar_type.get_fqn() for ar_type in ar_types]

    def get_vpkg(self):
        input_dir = self._args.files[0]

        if not self._args.oem_crt:
            self._log.error("oemsubca certificate required [-oem_crt]")
            return

        if not self._args.integrator_crt:
            self._log.error("integrator certificate required [-integrator_crt]")
            return

        if not self._args.pk:
            self._log.error("private key required [-pk]")
            return

        if not os.path.isdir(input_dir) :
            self._log.error("Make sure dir not is file")
            return

        arxml_files = [file for file in glob.glob(os.path.join(input_dir, '*.arxml'))]

        if len(arxml_files) != 1:
            self._log.error("Expected a single arxml file for generating the vehicle package")
            return

        return {'input_arxml' : arxml_files[0],
                'certificate_files': [self._args.oem_crt, self._args.integrator_crt] ,
                'private_key': self._args.pk,
                'output': self._args.output}

    def create_intermediate_model(self):
        """
        build and provide the intermediate model.
        """
        self._log.info("Creating the intermediate model from the ARXML input.")
        swc = []
        processes = []
        machines = []
        types = []
        swcl = []
        swp = []
        vpkg = {}
        if self._generate_all:
            swc = self.get_sw_components_fqn()
            processes = self.get_processes_fqn()
            machines = self.get_machines_fqn()
            swcl = self.get_sw_clusters_fqn()
            swp = self.get_sw_packages_fqn()

            if len(swc) == 0 and len(processes) == 0 and len(machines) == 0 and len(swcl) == 0 and len(swp) == 0:
                # generate types only if they are not already included by other options anyway
                types = self.get_types_fqn()
        else:
            if self._args.software_components:
               swc = self._find_target_sw_components_or_abort(self._args.software_components)

            if self._args.processes:
                processes = self._find_target_processes_or_abort(self._args.processes)

            if self._args.machines:
                machines = self._find_target_machines_or_abort(self._args.machines)

            if self._args.types:
                if self._args.types == ['ALL']:
                    types = self.get_types_fqn()
                else:
                    types = self._find_target_types_or_abort(self._args.types)

            if self._args.swcls:
                swcl = self._find_target_swcl_or_abort(self._args.swcls)

            if self._args.swps:
                swp = self._find_target_swp_or_abort(self._args.swps)

            if 'VPKG' in self._args.generate :
                vpkg = self.get_vpkg()

        return {
            "processes": self._get_processes_views(processes),
            "machines": self._get_machines_views(machines),
            "components": self._get_components_views(swc),
            "types": self._get_types_views(types),
            "swcl": self._swcl_swp_builder.get_sw_clusters_views(swcl),
            "swp": self._swcl_swp_builder.get_sw_packages_views(swp),
            "errors": self._interface_builder.get_error_domain_views(),
            "vpkg": vpkg,
        }
