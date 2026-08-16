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

"""
Network binding class.
"""

from generator.parser.network_binding_builder import NetworkBindingBuilder as NetworkBindingBuilder_v48
from generator.parser.v49.dds_deployment_builder_v49 import DdsServiceDeploymentBuilder_v49

class NetworkBindingBuilder_v49(NetworkBindingBuilder_v48):
    def __init__(self, model):
        super().__init__(model)
        self.dds_svc_deployment = DdsServiceDeploymentBuilder_v49(model)

    def _get_provided_ar_si_from_ar_port(self, ar_port_fqn):
        self._log.debug("Getting Provided ServiceInstances for port {}".format(ar_port_fqn))
        ar_si_to_app_endpoint_mappings = self.model.find_elements_of_type(
            'SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING',
            accept=lambda e: str(
                e.PORT_PROTOTYPE_IREF.TARGET_PORT_PROTOTYPE_REF) == ar_port_fqn)

        if ar_si_to_app_endpoint_mappings:
            endpoint_mapping = ar_si_to_app_endpoint_mappings[0]
            ar_process_refs = endpoint_mapping.find_elements_of_type(
                'PROCESS-REF', DEST='PROCESS')
            assert len(
                ar_process_refs) == 1, "Need exactly one PROCESS-REF " + \
                                       "for SI to app endpoint mapping: " + \
                                       endpoint_mapping.SHORT_NAME
            ar_si_someip_refs = endpoint_mapping.find_elements_of_type(
                'SERVICE-INSTANCE-REF',
                DEST='PROVIDED-SOMEIP-SERVICE-INSTANCE')
            ar_si_dds_refs = endpoint_mapping.find_elements_of_type(
                'SERVICE-INSTANCE-REF',
                DEST='DDS-PROVIDED-SERVICE-INSTANCE')
            ar_si_user_defined_refs = endpoint_mapping.find_elements_of_type(
                'SERVICE-INSTANCE-REF',
                DEST='PROVIDED-USER-DEFINED-SERVICE-INSTANCE')

            assert (len(ar_si_someip_refs) + len(ar_si_dds_refs) + len(ar_si_user_defined_refs)) == 1, \
                "Need exactly one SERVICE-INSTANCE-REF for " + \
                "SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING: " + \
                endpoint_mapping.SHORT_NAME

            ar_si_refs = list()
            if ar_si_someip_refs:
                ar_si_refs = ar_si_someip_refs
            if ar_si_user_defined_refs:
                ar_si_refs = ar_si_user_defined_refs
            if ar_si_dds_refs:
                ar_si_refs = ar_si_dds_refs
            return self.model.find_referable(str(ar_si_refs[0]))

    def _get_required_ar_si_from_ar_port(self, ar_port_fqn):
        self._log.debug("Getting Required ServiceInstances for port {}".format(ar_port_fqn))
        ar_si_to_app_endpoint_mappings = self.model.find_elements_of_type(
            'SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING',
            accept=lambda e: str(
                e.PORT_PROTOTYPE_IREF.TARGET_PORT_PROTOTYPE_REF) == ar_port_fqn)

        if ar_si_to_app_endpoint_mappings:
            endpoint_mapping = ar_si_to_app_endpoint_mappings[0]
            ar_process_refs = endpoint_mapping.find_elements_of_type(
                'PROCESS-REF', DEST='PROCESS')
            assert len(
                ar_process_refs) == 1, "Need exactly one PROCESS-REF " + \
                                       "for SI to app endpoint mapping: " + \
                                       endpoint_mapping.SHORT_NAME
            ar_si_someip_refs = endpoint_mapping.find_elements_of_type(
                'SERVICE-INSTANCE-REF',
                DEST='REQUIRED-SOMEIP-SERVICE-INSTANCE')
            ar_si_dds_refs = endpoint_mapping.find_elements_of_type(
                'SERVICE-INSTANCE-REF',
                DEST='DDS-REQUIRED-SERVICE-INSTANCE')
            ar_si_user_defined_refs = endpoint_mapping.find_elements_of_type(
                'SERVICE-INSTANCE-REF',
                DEST='REQUIRED-USER-DEFINED-SERVICE-INSTANCE')

            assert (len(ar_si_someip_refs) + len(ar_si_dds_refs) + len(ar_si_user_defined_refs)) == 1, \
                "Need exactly one SERVICE-INSTANCE-REF for " + \
                "SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING: " + \
                endpoint_mapping.SHORT_NAME

            ar_si_refs = list()
            if ar_si_someip_refs:
                ar_si_refs = ar_si_someip_refs
            if ar_si_user_defined_refs:
                ar_si_refs = ar_si_user_defined_refs
            if ar_si_dds_refs:
                ar_si_refs = ar_si_dds_refs
            return self.model.find_referable(str(ar_si_refs[0]))


    def get_si_mappings_from_ar_process(self, ar_process):
        self._log.debug("Getting ServiceInstances for process {}".format(
            ar_process.get_fqn()))
        ar_si_to_app_endpoint_mappings = self.model.find_elements_of_type(
            'SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_process.get_fqn())
        return self._get_si_mappings(ar_si_to_app_endpoint_mappings)

