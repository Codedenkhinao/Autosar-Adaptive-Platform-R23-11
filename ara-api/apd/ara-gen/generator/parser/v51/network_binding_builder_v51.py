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

from generator.parser.v50.network_binding_builder_v50 import NetworkBindingBuilder_v50
from generator.parser.v50.someip_svc_deployment_builder_v50 import SomeIpServiceDeploymentBuilder_v50
from generator.parser.tree_helper import get_element_or_die


class NetworkBindingBuilder_v51(NetworkBindingBuilder_v50):
    def __init__(self, model):
        super().__init__(model)
        self.someip_svc_deployment = SomeIpServiceDeploymentBuilder_v50(model)

    def _get_executable(self, ar_process):
        ar_executable_refs = get_element_or_die(ar_process, "EXECUTABLE-REFS/EXECUTABLE-REF")
        assert len(ar_executable_refs) == 1, "At most one Executable may be referenced for {}".format(
            ar_process.get_fqn())
        ar_executable = self.model.find_referable(ar_executable_refs[0].text)
        return ar_executable
