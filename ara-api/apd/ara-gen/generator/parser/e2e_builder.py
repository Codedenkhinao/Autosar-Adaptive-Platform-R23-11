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

import logging

from generator.parser.tree_helper import to_str, get_element_or_none, to_list, int_or_unmodified


class E2eBuilder:

    def __init__(self, model):
        self.model = model
        self._log = logging.getLogger(__name__)

    def get_e2e_provided_si_deployment(self):
        """
        Extract e2e event protection props information, will be returned as a
        dict with information
        """
        self._log.info("Extracting E2E event protection properties.")
        result = []
        self._log.debug("Extracting SERVICE-INSTANCE-REFs from the model depending on the communication protocol.")
        ar_someip_provided_si = self.model.find_elements_of_type('SERVICE-INSTANCE-REF',
                DEST='PROVIDED-SOMEIP-SERVICE-INSTANCE')
        ar_dds_provided_si = self.model.find_elements_of_type('SERVICE-INSTANCE-REF',
                DEST='DDS-PROVIDED-SERVICE-INSTANCE')
        ar_userdef_provided_si = self.model.find_elements_of_type('SERVICE-INSTANCE-REF',
                DEST='PROVIDED-USER-DEFINED-SERVICE-INSTANCE')

        ar_si_refs = set()
        if ar_someip_provided_si:
            ar_si_refs.update(ar_someip_provided_si)
        if ar_dds_provided_si:
            ar_si_refs.update(ar_dds_provided_si)
        if ar_userdef_provided_si:
            ar_si_refs.update(ar_userdef_provided_si)

        for ar_provided_ref in ar_si_refs:
            self._log.debug("Parsing the e2e configuration of Provided ServiceInstance {}".format(ar_provided_ref.text))
            ar_provided = self.model.find_referable(ar_provided_ref.text)
            service_interface_ref = get_element_or_none(ar_provided, "SERVICE-INTERFACE-DEPLOYMENT-REF")
            service_interface = self.model.find_referable(service_interface_ref.text)
            service_id = get_element_or_none(service_interface, "SERVICE-INTERFACE-ID")
            instance_id = get_element_or_none(ar_provided, "SERVICE-INSTANCE-ID")
            ar_e2e_event_protections = to_list(get_element_or_none(ar_provided, "E-2-E-EVENT-PROTECTION-PROPSS/END-2-END-EVENT-PROTECTION-PROPS"))

            for e2e_event_protection in ar_e2e_event_protections:
                self._log.debug("Parsing E-2-E-EVENT-PROTECTION {}".format(e2e_event_protection.get_fqn()))
                e2e_profile_configuration_ref = get_element_or_none(e2e_event_protection, "E-2-E-PROFILE-CONFIGURATION-REF")
                if e2e_profile_configuration_ref is not None:
                    e2e_profile_configuration = self.model.find_referable(e2e_profile_configuration_ref.text)
                    max_delta_counter = get_element_or_none(e2e_profile_configuration, "MAX-DELTA-COUNTER")
                    max_error_state_init = get_element_or_none(e2e_profile_configuration,"MAX-ERROR-STATE-INIT")
                    max_error_state_invalid = get_element_or_none(e2e_profile_configuration, "MAX-ERROR-STATE-INVALID")
                    max_error_state_valid = get_element_or_none(e2e_profile_configuration, "MAX-ERROR-STATE-VALID")
                    min_ok_state_init = get_element_or_none(e2e_profile_configuration, "MIN-OK-STATE-INIT")
                    min_ok_state_invalid = get_element_or_none(e2e_profile_configuration, "MIN-OK-STATE-INVALID")
                    min_ok_state_valid = get_element_or_none(e2e_profile_configuration, "MIN-OK-STATE-VALID")
                    profile_name = get_element_or_none(e2e_profile_configuration, "PROFILE-NAME")
                    window_size_valid = get_element_or_none(e2e_profile_configuration, "WINDOW-SIZE-VALID")
                    window_size_invalid = get_element_or_none(e2e_profile_configuration, "WINDOW-SIZE-INVALID")
                    window_size_init = get_element_or_none(e2e_profile_configuration, "WINDOW-SIZE-INIT")
                event_ref = get_element_or_none(e2e_event_protection, "EVENT-REF")
                if event_ref is not None:
                    event_deployment = self.model.find_referable(event_ref.text)
                    event_id = get_element_or_none(event_deployment, "EVENT-ID")

                result.append(
                    {
                        "e2e_event_protection_props": {
                            "dataId": get_element_or_none(e2e_event_protection, "DATA-IDS/DATA-ID"),
                            "maxDataLength": get_element_or_none(e2e_event_protection, "MAX-DATA-LENGTH"),
                            "minDataLength": get_element_or_none(e2e_event_protection, "MIN-DATA-LENGTH"),
                            "maxDeltaCounter": max_delta_counter,
                            "maxErrorStateInit": max_error_state_init,
                            "maxErrorStateInvalid": max_error_state_invalid,
                            "maxErrorStateValid": max_error_state_valid,
                            "minOkStateInit": min_ok_state_init,
                            "minOkStateInvalid": min_ok_state_invalid,
                            "minOkStateValid": min_ok_state_valid,
                            "profileName": to_str(profile_name),
                            "windowSizeValid": window_size_valid,
                            "windowSizeInvalid": window_size_invalid,
                            "windowSizeInit": window_size_init
                        },
                        "instance_id": instance_id,
                        "eventId": event_id,
                        "serviceId": int_or_unmodified(service_id),
                        "offset": 0 # Hard codded value.
                    })

        return result

