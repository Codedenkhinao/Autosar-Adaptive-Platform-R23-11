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

from generator.parser.tree_helper import get_element_or_die, get_element_or_none, to_list
from generator.parser.v49.dds_deployment_builder_v49 import DdsServiceDeploymentBuilder_v49


class DdsServiceDeploymentBuilder_v50(DdsServiceDeploymentBuilder_v49):

    def get_instance_deployment(self, ar_si):
        self._log.debug("Getting deployment for ServiceInstance {}".format(
            ar_si.get_fqn()))

        result = super().get_instance_deployment(ar_si)
        ar_dds_event_deployments = get_element_or_none(ar_si, "EVENT-DEPLOYMENTS/DDS-EVENT-DEPLOYMENT")
        ar_dds_event_deployments = to_list(ar_dds_event_deployments)
        for ar_ed in ar_dds_event_deployments:
            if get_element_or_none(ar_ed, "TRIGGER-REF") is not None:
                key = get_element_or_die(ar_ed, "TRIGGER-REF").text
                result["triggers"][key] = self._get_event_deployment(ar_ed)
        
        return result
    
    def populate_deployment(self, service, deployment):
        super().populate_deployment(service, deployment)
        self._log.info("Populating the Service Deployment for Service {}".format(service))
        if deployment.required:
            self._populate_event_deployment(
                service.triggers, deployment.required['triggers'], deployment.required['events_qos'])
        elif deployment.provided:
            self._populate_event_deployment(
                service.triggers, deployment.provided['triggers'], deployment.provided['events_qos'])

