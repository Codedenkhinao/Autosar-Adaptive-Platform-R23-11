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

from generator.parser.execution_manifest_builder import ExecutionManifestBuilder

class ExecutionManifestBuilder_v49(ExecutionManifestBuilder):

    def __init__(self, model):
        super().__init__(model)

    def _read_command_line(self, ar_startup_config):
        arguments = []
        ar_args = get_element_or_none(ar_startup_config, "PROCESS-ARGUMENTS/PROCESS-ARGUMENT")
        ar_args = to_list(ar_args)
        for ar_arg in ar_args:
            arg = to_str(get_element_or_die(ar_arg, "ARGUMENT"))
            arguments.append(arg)

        return arguments

    def _read_startup_config(self, ar_startup_config):
        result = super()._read_startup_config(ar_startup_config)
        termination_behavior = to_str(get_element_or_none(ar_startup_config, "TERMINATION-BEHAVIOR"))
        execution_error = None
        ar_execution_error_ref = get_element_or_none(ar_startup_config, "EXECUTION-ERROR-REF")
        if ar_execution_error_ref is not None:
            ar_execution_error = self.model.find_referable(ar_execution_error_ref.text)
            execution_error = positive_int(get_element_or_die(ar_execution_error, "EXECUTION-ERROR"))
        return {
            "termination_behavior": termination_behavior,
            "execution_error": execution_error,
            **result
        }

    def read_sd_startup_config(self, ar_sd_startup_config):
        return self._read_sd_startup_config(ar_sd_startup_config, magic_name_for_machine_state="MachineFG")

    def read_em_info(self, ar_process):
        self._log.debug("Parsing the Execution Manifest information.")
        result = super().read_em_info(ar_process)
        ar_fc_affiliation = get_element_or_none(ar_process, "FUNCTION-CLUSTER-AFFILIATION")
        if ar_fc_affiliation:
            self._log.debug("Found FunctionClusterAffiliation {} for Process {}".format(
                ar_fc_affiliation.text, ar_process.get_fqn()))
            result["function_cluster_affiliation"] = ar_fc_affiliation.text
        return result
