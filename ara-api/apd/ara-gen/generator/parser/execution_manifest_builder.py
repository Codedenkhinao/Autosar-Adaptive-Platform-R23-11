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
import logging

# pylint: enable=line-too-long
from generator.parser.tree_helper import float_as_stripped_str, get_element, get_element_or_die, get_element_or_none, positive_int, to_list, to_str, to_nanoseconds, to_camelCase

class ExecutionManifestBuilder():

    def __init__(self, model):
        self.model = model

        self._log = logging.getLogger(__name__)

    def read_em_info(self, ar_process):
        self._log.info("Parsing the Execution Manifest information of Process {}".format(ar_process.get_fqn()))
        result = {"platform_application": None, "timer_granularity": None}

        self._log.debug("Checking PROCESS-TO-MACHINE-MAPPINGs for Process {}".format(ar_process.SHORT_NAME))
        ar_process_machine_mappings = self.model.find_elements_of_type("PROCESS-TO-MACHINE-MAPPING", PROCESS_REF=ar_process.get_fqn())
        if ar_process_machine_mappings:
            # @uptrace{constr_1553}
            assert len(ar_process_machine_mappings) == 1, "constr_1553 violated: {} found in more than one PROCESS-TO-MACHINE-MAPPING".format(ar_process.get_fqn())
            ar_process_machine_mapping = ar_process_machine_mappings[0]
            ar_shall_run_on_refs = to_list(get_element_or_none(ar_process_machine_mapping, "SHALL-RUN-ON-REFS/SHALL-RUN-ON-REF"))
            ar_shall_not_run_on_refs = to_list(get_element_or_none(ar_process_machine_mapping, "SHALL-NOT-RUN-ON-REFS/SHALL-NOT-RUN-ON-REF"))
            shall_run_on_cores = self._get_cores(ar_shall_run_on_refs)
            shall_not_run_on_cores = self._get_cores(ar_shall_not_run_on_refs)

            # @uptrace{constr_1677}
            assert not (shall_run_on_cores and shall_not_run_on_cores), "Shall-run-on and shall-not-run-on "
            "for process {} are mutually exclusive, see constr_1677".format(ar_process.get_fqn())

            if shall_run_on_cores:
                self._check_core_machine_assignment(shall_run_on_cores, self.model.find_referable(ar_process_machine_mapping.MACHINE_REF))
                result["shall_run_on"] = shall_run_on_cores
            if shall_not_run_on_cores:
                self._check_core_machine_assignment(shall_not_run_on_cores, self.model.find_referable(ar_process_machine_mapping.MACHINE_REF))
                result["shall_not_run_on"] = shall_not_run_on_cores     

        result["pre_mapping"] = to_str(get_element_or_none(ar_process, "PRE-MAPPING"))
        
        ar_executable = self._get_executable(ar_process)
        self._log.trace("Checking CATEGORY, MINIMUM-TIMER-GRANULARITY, REPORTING-BEHAVIOR and VERSION of EXECUTABLE {}"
                        .format(ar_executable.get_fqn()))
        ar_category = get_element_or_none(ar_executable, "CATEGORY")
        ar_timer_granularity = get_element_or_none(ar_executable, "MINIMUM-TIMER-GRANULARITY")
        ar_reporting_behavior = get_element_or_none(ar_executable, "REPORTING-BEHAVIOR")
        ar_version = get_element_or_none(ar_executable, "VERSION")
        if ar_category:
            result["platform_application"] = ar_category.text.upper() == "PLATFORM_LEVEL"
        if ar_timer_granularity:
            result["timer_granularity"] = int(float(ar_timer_granularity.text))
        if ar_reporting_behavior:
          if ar_reporting_behavior.text == "DOES-NOT-REPORT-EXECUTION-STATE":
            result["execution_state_reporting_behavior"] = "does_not_report"
          else:
            result["execution_state_reporting_behavior"] = "reports"
        if ar_version:
            result["version"] = ar_version.text
        
        ar_attempts = get_element_or_none(ar_process, "NUMBER-OF-RESTART-ATTEMPTS")
        if ar_attempts:
            self._log.trace("NUMBER-OF-RESTART-ATTEMPTS for Process {} is {}"
                            .format(ar_process.SHORT_NAME, ar_attempts))
            result["number_of_restart_attempts"] = positive_int(ar_attempts)

        ar_sd_startup_configs = get_element_or_none(ar_process, "STATE-DEPENDENT-STARTUP-CONFIGS/STATE-DEPENDENT-STARTUP-CONFIG")
        ar_sd_startup_configs = to_list(ar_sd_startup_configs)
        startup_configs = []
        for ar_sd_startup_config in ar_sd_startup_configs:
            md_startup_config = self.read_sd_startup_config(ar_sd_startup_config)
            startup_configs.append(md_startup_config)

        self._check_startup_configs(startup_configs)

        result["startup_configs"] = startup_configs
        result["deterministic_client_resource_needs"] = self._read_deterministic_client_resource_needs(ar_process)
        result["deterministic_client"] = self._read_deterministic_client(ar_process)
        return result

    def read_sd_startup_config(self, ar_sd_startup_config):
        return self._read_sd_startup_config(ar_sd_startup_config, magic_name_for_machine_state="MachineState")

    def _get_cores(self, ar_core_refs):
        cores = []
        processor = None
        for ar_core_ref in ar_core_refs:
            ar_core = self.model.find_referable(ar_core_ref.text)
            self._log.debug("ProcessorCore {} found".format(ar_core.get_fqn()))
            if processor is None:
                processor = self.model.parent(ar_core_ref.text)
            else:
                # @uptrace{constr_1676}
                assert processor == self.model.parent(ar_core_ref.text), \
                   "Violation of constr_1676: all ProcessorCores shall be aggregated by the same Processor. Mismatch in {} and {}".format(processor, self.model.parent(ar_core_ref.text))
                            
            cores.append({
                "name": ar_core.get_fqn(),
                "processor_name": processor,
                "core": ar_core.CORE_ID
            })
        return cores
    
    def _read_sd_startup_config(self, ar_sd_startup_config, magic_name_for_machine_state):
        self._log.info("Parsing STATE-DEPENDENT-STARTUP-CONFIG for Process {}".format(ar_sd_startup_config.get_fqn()))
        fg_modes = []
        machine_states = []
        ar_fg_modes = get_element_or_none(ar_sd_startup_config, "FUNCTION-GROUP-STATE-IREFS/FUNCTION-GROUP-STATE-IREF")
        ar_fg_modes = to_list(ar_fg_modes)
        # @uptrace{constr_3423}
        assert len(ar_fg_modes) != 0, "Violation of constr_3423: {} shall refer to at least one FunctionGroupState".format(ar_sd_startup_config)
        for ar_fg_mode in ar_fg_modes:
            ar_mode_group_ref = get_element_or_die(ar_fg_mode, "CONTEXT-MODE-DECLARATION-GROUP-PROTOTYPE-REF")
            ar_mode_ref = get_element_or_die(ar_fg_mode, "TARGET-MODE-DECLARATION-REF")
            ar_mode_group = self.model.find_referable(ar_mode_group_ref.text)
            mode_group = ar_mode_group.SHORT_NAME
            ar_mode = self.model.find_referable(ar_mode_ref.text)
            mode = ar_mode.SHORT_NAME
            assert mode != "Off", "StateDependentStartupConfig references Off state, violation of constr_3424"
            if ar_mode_group.SHORT_NAME == magic_name_for_machine_state:
                machine_states.append(mode)
            else:
                fg_modes.append({"mode_group": mode_group, "mode": mode})
        
        assert not (fg_modes and machine_states), "Detected assignment to Machine FunctionGroup and another FunctionGroup, violation of constr_1688"
        if fg_modes:
            fg_name = fg_modes[0].get("mode_group")
            for fg_mode in fg_modes:
              assert fg_mode.get("mode_group") == fg_name, "Different FunctionGroup names in StartupConfig, violation of constr_1688"

        # @uptrace{constr_10176}
        ar_startup_config_ref = get_element_or_die(ar_sd_startup_config, "STARTUP-CONFIG-REF")
        ar_startup_config = self.model.find_referable(ar_startup_config_ref.text)
        startup_config = self._read_startup_config(ar_startup_config)

        dependencies = []
        ar_exec_dependencies = get_element_or_none(ar_sd_startup_config, "EXECUTION-DEPENDENCYS/EXECUTION-DEPENDENCY")
        if ar_exec_dependencies is not None:
            self._log.info("Parsing the EXECUTION-DEPENDENCYS of STATE-DEPENDENT-STARTUP-CONFIG for Process {}"
                           .format(ar_sd_startup_config.get_fqn()))
            ar_exec_dependencies_list = to_list(ar_exec_dependencies)
            # @uptrace{constr_10411}
            assert len(ar_fg_modes) == 1, \
                "Violation of constr_10411: StateDependentStartupConfig has an execution dependency but more than one FunctionGroupState reference, namely {}".format(len(ar_fg_modes))
            fg_name = get_element_or_die(ar_fg_modes[0], "CONTEXT-MODE-DECLARATION-GROUP-PROTOTYPE-REF").text
            state_name = get_element_or_die(ar_fg_modes[0], "TARGET-MODE-DECLARATION-REF").text
            for ar_exec_dependency in ar_exec_dependencies_list:
                ar_mode_group_ref = get_element_or_die(ar_exec_dependency, "PROCESS-STATE-IREF/CONTEXT-MODE-DECLARATION-GROUP-PROTOTYPE-REF")
                ar_mode_ref = get_element_or_die(ar_exec_dependency, "PROCESS-STATE-IREF/TARGET-MODE-DECLARATION-REF")
                ar_mode = self.model.find_referable(ar_mode_ref.text)
                mode = ar_mode.SHORT_NAME
                # @uptrace{SWS_EM_CONSTR_1744, f00a16f43daae209d6d61ca1fce5c97b4684a004}
                assert mode == "Running" or mode == "Terminated", \
                    "Violation of SWS_EM_CONSTR_1744: ExecutionDependency on {}.{}, but only Running or Terminated state are allowed".format(process, mode)

                process_ref = self.model.parent(ar_mode_group_ref.text)
                ar_dep_process = self.model.find_referable(process_ref)
                process = ar_dep_process.SHORT_NAME
                # @uptrace{constr_1689}
                ar_dep_process_sd_startup_configs = get_element_or_none(ar_dep_process, "STATE-DEPENDENT-STARTUP-CONFIGS/STATE-DEPENDENT-STARTUP-CONFIG")
                found_sd_startup_config = False
                # workaround as some system components do not yet define StateDependentStartupConfigs. See TFAPD-5434.
                if ar_dep_process_sd_startup_configs is None:
                    found_sd_startup_config = True
                else:
                    for ar_dep_process_sd_startup_config in to_list(ar_dep_process_sd_startup_configs):
                        ar_dep_process_fg_states = to_list(get_element_or_die(ar_dep_process_sd_startup_config, "FUNCTION-GROUP-STATE-IREFS/FUNCTION-GROUP-STATE-IREF"))
                        for ar_dep_process_fg_state in ar_dep_process_fg_states:
                            fg_ref = get_element_or_die(ar_dep_process_fg_state, "CONTEXT-MODE-DECLARATION-GROUP-PROTOTYPE-REF")
                            state_ref = get_element_or_die(ar_dep_process_fg_state, "TARGET-MODE-DECLARATION-REF")
                            if fg_ref.text == fg_name and state_ref.text == state_name:
                                found_sd_startup_config = True
                                if mode == "Terminated":
                                    ar_dep_process_startup_config_ref = get_element_or_die(ar_dep_process_sd_startup_config, "STARTUP-CONFIG-REF")
                                    ar_dep_process_startup_config = self.model.find_referable(ar_dep_process_startup_config_ref.text)
                                    ar_dep_process_termination_behavior = get_element_or_none(ar_dep_process_startup_config, "TERMINATION-BEHAVIOR")
                                    # @uptrace{SWS_EM_CONSTR_0001, 957b6e4c5ea6b5837177368eac9143044606c4b0}
                                    assert ar_dep_process_termination_behavior == None or ar_dep_process_termination_behavior == "PROCESS-IS-SELF-TERMINATING", \
                                        "Violation of SWS_EM_CONSTR_0001: ExecutionDependency on Terminated state can only be towards self-terminating processes, but {} is not self-terminating".format(process)
            
                assert found_sd_startup_config, "Violation of constr_1689: Execution Dependency cannot be fulfilled as {} is not configured to run in {}".format(process, state_name)

                dependencies.append({"process": process, "mode": mode})

        resource_group = None
        ar_resource_group_ref = get_element_or_die(ar_sd_startup_config, "RESOURCE-GROUP-REF") # constr_10175
        if ar_resource_group_ref:
            self._log.info("Found RESOURCE-GROUP assignment {} in STATE-DEPENDENT-STARTUP-CONFIG for Process {}"
                           .format(ar_resource_group_ref.text, ar_sd_startup_config.get_fqn()))
            ar_resource_group = self.model.find_referable(ar_resource_group_ref.text)
            resource_group = ar_resource_group.SHORT_NAME

        ar_startup_config_ref = get_element_or_none(ar_sd_startup_config, "STARTUP-CONFIG-REF")
        if ar_startup_config_ref:
            ar_startup_config = self.model.find_referable(ar_startup_config_ref.text)
            startup_config = self._read_startup_config(ar_startup_config)

        memory_usage = self._read_memory_usage(ar_sd_startup_config)
        return {
            "dependencies": dependencies,
            "fg_modes": fg_modes,
            "machine_states": machine_states,
            "memory_usage": memory_usage,
            "resource_group": resource_group,
            **startup_config
        }
    
    def _get_executable(self, ar_process):
        self._log.debug("Checking for a referenced EXECUTABLE in Process {}".format(ar_process.SHORT_NAME))
        ar_executable_ref = get_element_or_none(ar_process, "EXECUTABLE-REF")
        ar_executable = self.model.find_referable(ar_executable_ref.text)
        return ar_executable

    def _check_startup_configs(self, startup_configs):
        if startup_configs:
            first_fg_mode_entry = startup_configs[0].get("fg_modes")
            if first_fg_mode_entry: # process is assigned to a custom FG
                fg_name = first_fg_mode_entry[0].get("mode_group")
                mode_list = []
                for startup_config in startup_configs:
                    # first check for unique assignment of process to the found FunctionGroup.
                    assert not startup_config.get("machine_states"), "Process assigned to MachineFG and other FG in different StartupConfigs."
                    fg_name_of_startup_config = startup_config.get("fg_modes")[0].get("mode_group")
                    assert fg_name == fg_name_of_startup_config, "FunctionGroup mismatch over different StartupConfigs."
                    # check that each obtained FunctionGroupState does not appear twice, see constr_3396
                    for fg_mode in startup_config.get("fg_modes"):
                        mode_name = fg_mode.get("mode")
                        assert mode_name not in mode_list, "Same FunctionGroupState appearing in different StartupConfigurations, violating constr_3396"
                        mode_list.append(mode_name)

            else: # process is assigned to MachineFG.
                machine_fg_list = []
                for startup_config in startup_configs:
                    assert not startup_config.get("fg_modes"), "Process assigned to MachineFG and other FG in different StartupConfigs."
                    for machine_fg_state in startup_config.get("machine_states"):
                        assert machine_fg_state not in machine_fg_list, "Same MachineFG state appearing in different StartupConfigurations, violating constr_3396"
                        machine_fg_list.append(machine_fg_state)

    def _read_deterministic_client_resource_needs(self, ar_process):
        ar_process_design_ref = get_element_or_none(ar_process, "DESIGN-REF")
        if ar_process_design_ref is None:
            return None
        
        ar_process_design = self.model.find_referable(ar_process_design_ref.text)
        ar_deterministic_client_resource_needs = to_list(get_element_or_none(ar_process_design, 
                    "DETERMINISTIC-CLIENT-RESOURCE-NEEDSS/DETERMINISTIC-CLIENT-RESOURCE-NEEDS"))
        deterministic_client_resource_needs = []
        for ar_deterministic_client_resource_need in ar_deterministic_client_resource_needs:
            deterministic_client_resource_needs.append({
                "hardware_platform": to_str(get_element_or_none(ar_deterministic_client_resource_need, "HARDWARE-PLATFORM")),
                "init_number_of_instructions": positive_int(to_str(get_element_or_none(ar_deterministic_client_resource_need, "INIT-RESOURCE/NUMBER-OF-INSTRUCTIONS"))),
                "init_sequential_instructions_begin": positive_int(to_str(get_element_or_none(ar_deterministic_client_resource_need, "INIT-RESOURCE/SEQUENTIAL-INSTRUCTIONS-BEGIN"))),
                "init_sequential_instructions_end": positive_int(to_str(get_element_or_none(ar_deterministic_client_resource_need, "INIT-RESOURCE/SEQUENTIAL-INSTRUCTIONS-END"))),
                "init_speedup": float_as_stripped_str(float(to_str(get_element_or_none(ar_deterministic_client_resource_need, "INIT-RESOURCE/SPEEDUP")))),
                "run_number_of_instructions": positive_int(to_str(get_element_or_none(ar_deterministic_client_resource_need, "RUN-RESOURCE/NUMBER-OF-INSTRUCTIONS"))),
                "run_sequential_instructions_begin": positive_int(to_str(get_element_or_none(ar_deterministic_client_resource_need, "RUN-RESOURCE/SEQUENTIAL-INSTRUCTIONS-BEGIN"))),
                "run_sequential_instructions_end": positive_int(to_str(get_element_or_none(ar_deterministic_client_resource_need, "RUN-RESOURCE/SEQUENTIAL-INSTRUCTIONS-END"))),
                "run_speedup": float_as_stripped_str(float(to_str(get_element_or_none(ar_deterministic_client_resource_need, "RUN-RESOURCE/SPEEDUP"))))
            })
        return deterministic_client_resource_needs
    
    def _read_deterministic_client(self, ar_process):
        ar_deterministic_client_ref = get_element_or_none(ar_process, "DETERMINISTIC-CLIENT-REF")
        if ar_deterministic_client_ref is None:
            return None

        ar_deterministic_client = self.model.find_referable(ar_deterministic_client_ref.text)
        return {
            "cycle_time_value": float_as_stripped_str(float(to_str(get_element_or_none(ar_deterministic_client, "CYCLE-TIME-VALUE")))),
            "number_of_workers": positive_int(to_str(get_element_or_none(ar_deterministic_client, "NUMBER-OF-WORKERS")))
        }

    def _read_startup_config(self, ar_startup_config):
        self._log.info("Parsing StartupConfig {}".format(ar_startup_config.get_fqn()))
        environment_vars = []
        arguments = []
        scheduling_policy = to_str(get_element_or_none(ar_startup_config, "SCHEDULING-POLICY"))
        scheduling_priority = to_str(get_element_or_none(ar_startup_config, "SCHEDULING-PRIORITY"))
        environment_vars = self._read_env_variables(ar_startup_config)
        arguments = self._read_command_line(ar_startup_config)
        enter_exit_timeout = self.read_timeout(get_element_or_none(ar_startup_config, "TIMEOUT"))

        return {
            "scheduling_policy": scheduling_policy,
            "scheduling_priority": scheduling_priority,
            "environment_vars": environment_vars,
            "arguments": arguments,
            "enter_exit_timeout": enter_exit_timeout
        }

    def _read_memory_usage(self, ar_startup_config):
        self._log.debug("Reading MEMORY-CONSUMPTION from {}".format(ar_startup_config.get_fqn()))
        ar_memory_usage = get_element_or_none(
            ar_startup_config, "RESOURCE-CONSUMPTION/SYSTEM-MEMORY-USAGES/SYSTEM-MEMORY-USAGE/MEMORY-CONSUMPTION")
        if ar_memory_usage:
            return positive_int(to_str(ar_memory_usage))
        return None

    def _check_core_machine_assignment(self, cores, ar_machine):
        machine_core_list = []
        processor_list = to_list(get_element_or_die(ar_machine, "PROCESSORS/PROCESSOR"))
        for processor in processor_list:
            processor_core_list = to_list(get_element_or_die(processor, "CORES/PROCESSOR-CORE"))
            machine_core_list += [processor_core.get_fqn() for processor_core in processor_core_list]
        for core in cores:
            self._log.debug("Checking assignment of Core {} to Machine {}".format(core, ar_machine.get_fqn()))
            # @uptrace{constr_3393}
            assert core.get("name") in machine_core_list, "Violation of constr_3393: {} is not part of machine {}".format(core.get("name"), ar_machine.get_fqn())

    def _read_env_variables(self, object_to_read_from):
      self._log.info("Reading Environment Variables from StartupConfig {}".format(object_to_read_from.get_fqn()))
      environment_vars = []
      ar_envs = get_element_or_none(object_to_read_from, "ENVIRONMENT-VARIABLES/TAG-WITH-OPTIONAL-VALUE")
      ar_envs = to_list(ar_envs)
      for ar_env in ar_envs:
          var_name = ar_env.KEY
          var_value = to_str(get_element_or_none(ar_env, "VALUE"))
          environment_vars.append({"var_name": var_name, "var_value": var_value})
      return environment_vars
    
    def _read_command_line(self, ar_startup_config):
        self._log.info("Parsing arguments passed to application for StartupConfig {}"
                       .format(ar_startup_config.get_fqn()))
        arguments = []
        ar_args = get_element_or_none(ar_startup_config, "STARTUP-OPTIONS/STARTUP-OPTION")
        ar_args = to_list(ar_args)
        for ar_arg in ar_args:
            kind = to_str(get_element_or_die(ar_arg, "OPTION-KIND"))
            if kind == "COMMAND-LINE-SIMPLE-FORM":
                arg = to_str(get_element_or_die(ar_arg, "OPTION-ARGUMENT"))
                argument_str = "{}".format(arg)
            else:
                name = to_str(get_element_or_die(ar_arg, "OPTION-NAME"))
                arg = to_str(get_element_or_none(ar_arg, "OPTION-ARGUMENT"))
                if kind == "COMMAND-LINE-LONG-FORM":
                    if arg:
                        argument_str = "--{}={}".format(name, arg)
                    else:
                        argument_str = "--{}".format(name)
                elif kind == "COMMAND-LINE-SHORT-FORM":
                    if arg:
                        argument_str = "-{} {}".format(name, arg)
                    else:
                        argument_str = "-{}".format(name)
                else:
                    assert False, "Unexpected option kind {}".format(kind)
            arguments.append(argument_str)

        return arguments
            
    def read_timeout(self, ar_timeout):
        self._log.trace("Reading Timeout information.")
        if ar_timeout is None:
            return None
        ar_enter_timeout = get_element_or_none(ar_timeout, "ENTER-TIMEOUT-VALUE")
        ar_exit_timeout = get_element_or_none(ar_timeout, "EXIT-TIMEOUT-VALUE")
        return {
            "enter_timeout_ns": to_nanoseconds(ar_enter_timeout),
            "exit_timeout_ns": to_nanoseconds(ar_exit_timeout)
        }
