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

from generator.parser.tree_helper import get_element_or_none, get_element_or_die, to_list, to_str
from generator.parser.tree_helper import float_as_stripped_str, positive_int

from generator.parser.v49.execution_manifest_builder_v49 import ExecutionManifestBuilder_v49

class ExecutionManifestBuilder_v51(ExecutionManifestBuilder_v49):

    def __init__(self, model):
        super().__init__(model)

    def _get_executable(self, ar_process):
        self._log.debug("Looking for referenced Executables for Process {}.".format(ar_process.get_fqn()))
        ar_executable_refs = to_list(get_element_or_none(ar_process, "EXECUTABLE-REFS/EXECUTABLE-REF"))
        ar_executable = None
        if ar_executable_refs is not None:
            assert len(ar_executable_refs) == 1, "At most one Executable may be referenced for {}".format(
                ar_process.get_fqn())
            ar_executable = self.model.find_referable(ar_executable_refs[0].text)
            self._log.info("Found Executable {}.".format(ar_executable.get_fqn()))
        return ar_executable
    
    def _read_deterministic_client(self, ar_process):
        self._log.trace("Parsing the DeterministicClient configuration for Process {}".format(ar_process.SHORT_NAME))

        ar_proc_to_machine_mapping = to_list(self.model.find_elements_of_type("PROCESS-TO-MACHINE-MAPPING",
                                                                              PROCESS_REF=ar_process.get_fqn()))
        assert len(ar_proc_to_machine_mapping) == 1, "Invalid number of ProcessToMachineMappings found for {},"
        " namely {}.".format(ar_process.get_fqn(), len(ar_proc_to_machine_mapping))
        ar_deterministic_client_refs = ar_proc_to_machine_mapping[0].find_elements_of_type(
            "NON-OS-MODULE-INSTANTIATION-REF", DEST='DETERMINISTIC-CLIENT')
        if ar_deterministic_client_refs:
            assert len(ar_deterministic_client_refs) == 1, "At most one DeterminsticClient may be referenced by {},"
            " but {} are referenced".format(ar_process.get_fqn(), len(ar_deterministic_client_refs))
            ar_deterministic_client_ref = ar_deterministic_client_refs[0]
            ar_deterministic_client = self.model.find_referable(ar_deterministic_client_ref.text)
            self._log.debug("Found DeterministicClient config {}".format(ar_deterministic_client.get_fqn()))
            return {
                "cycle_time_value": float_as_stripped_str(float(to_str(get_element_or_none(ar_deterministic_client,
                                                                                           "CYCLE-TIME-VALUE")))),
                "number_of_workers": positive_int(to_str(get_element_or_none(ar_deterministic_client,
                                                                             "NUMBER-OF-WORKERS")))
            }
        self._log.trace("Found no DeterministicClient configs for Process {}".format(ar_process.SHORT_NAME))
        return None

    def _get_executable_ref_from_design(self, ar_process_design):
        self._log.debug("Looking for Executable references for ProcessDesign {}.".format(ar_process_design.get_fqn()))
        ar_executable_refs = to_list(get_element_or_none(ar_process_design, "EXECUTABLE-REFS/EXECUTABLE-REF"))
        ar_executable_ref = None
        if ar_executable_refs is not None:
            assert len(ar_executable_refs) == 1, "At most one Executable may be referenced for {}".format(
                ar_process_design.get_fqn())
            ar_executable_ref = ar_executable_refs[0]
            self._log.info("Found Executable reference {}".format(ar_executable_ref.text))
        return ar_executable_ref
    
    def _read_memory_usage(self, ar_startup_config):
        self._log.debug("Reading MEMORY-CONSUMPTION from {}".format(ar_startup_config.get_fqn()))
        ar_memory_usage = get_element_or_none(
            ar_startup_config, "RESOURCE-CONSUMPTION/MEMORY-USAGES/MEMORY-USAGE/MEMORY-CONSUMPTION")
        if ar_memory_usage:
            return positive_int(to_str(ar_memory_usage))
        return None
