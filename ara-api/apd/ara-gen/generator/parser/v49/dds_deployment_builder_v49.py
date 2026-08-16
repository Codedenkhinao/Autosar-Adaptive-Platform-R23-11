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
from generator.parser.dds_deployment_builder import DdsServiceDeploymentBuilder


class DdsServiceDeploymentBuilder_v49(DdsServiceDeploymentBuilder):

    def _get_field_deployment(self, ar_si, ar_field_depl):
        self._log.debug("Getting field deployment {} from ServiceInstance {}".format
                        (ar_field_depl.get_fqn(), ar_si.get_fqn()))
        result = {"getter": {}, "setter": {}, "notifier": {}}
        req_topic = get_element_or_die(ar_si, "FIELD-REQUEST-TOPIC-NAME").text
        rep_topic = get_element_or_die(ar_si, "FIELD-REPLY-TOPIC-NAME").text
        protocols = self._get_protocols(ar_si)
        result['getter'] = {
            "name" : "artifical_get",
            "protocols" : protocols,
            "request_topic" : req_topic,
            "reply_topic" : rep_topic
        }
        result['setter'] = {
            "name" : "artifical_set",
            "protocols" : protocols,
            "request_topic" : req_topic,
            "reply_topic" : rep_topic
        }

        ar_notifier = get_element_or_none(ar_field_depl, "NOTIFIER")
        if ar_notifier is not None:
            result['notifier'] = self._get_event_deployment(ar_notifier)

        return result


    def _get_method_deployment(self, ar_si):
        self._log.debug("Getting method deployment for ServiceInstance {}".format(
            ar_si.get_fqn()))
        return {
            "name" : "artifical_method",
            "protocols" : self._get_protocols(ar_si),
            "request_topic" : get_element_or_die(ar_si, "METHOD-REQUEST-TOPIC-NAME").text,
            "reply_topic" : get_element_or_die(ar_si, "METHOD-REPLY-TOPIC-NAME").text
        }


    def get_instance_deployment(self, ar_si):
        self._log.debug("Getting deployment for ServiceInstance {}".format(
            ar_si.get_fqn()))
        result = {
            "service_id" : str(get_element_or_die(ar_si, "SERVICE-INTERFACE-ID")),
            "events" : {}, "methods" : {}, "fields" : {} , "triggers" : {}
        }

        ar_dds_event_deployments = get_element_or_none(ar_si, "EVENT-DEPLOYMENTS/DDS-EVENT-DEPLOYMENT")
        ar_dds_event_deployments = to_list(ar_dds_event_deployments)
        for ar_ed in ar_dds_event_deployments:
            if get_element_or_none(ar_ed, "EVENT-REF") is not None:
                key = get_element_or_die(ar_ed, "EVENT-REF").text
                result["events"][key] = self._get_event_deployment(ar_ed)

        ar_interface_ref = get_element_or_die(ar_si, "SERVICE-INTERFACE-REF")
        ar_interface = self.arxml_root.find_referable(ar_interface_ref.text)
        ar_methods = get_element_or_none(ar_interface, "METHODS/CLIENT-SERVER-OPERATION")
        ar_methods = to_list(ar_methods)

        for ar_m in ar_methods:
            key = ar_m.get_fqn()
            result["methods"][key] = self._get_method_deployment(ar_si)

        ar_dds_field_deployments = get_element_or_none(ar_si, "FIELD-DEPLOYMENTS/DDS-FIELD-DEPLOYMENT")
        ar_dds_field_deployments = to_list(ar_dds_field_deployments)
        for ar_fd in ar_dds_field_deployments:
            key = get_element_or_die(ar_fd, "FIELD-REF").text
            result["fields"][key] = self._get_field_deployment(ar_si, ar_fd)

        return result


    def get_provided_si_deployment(self, provided_si):
        self._log.debug("Getting the deployment for provided ServiceInstance {}".format(provided_si.SHORT_NAME))
        result = super().get_provided_si_deployment(provided_si)
        result["methods_qos"] = {
            "artifical_method": result["qos_profile"]
        }
        result["fields_getset_qos"] = {
            "artifical_get": result["qos_profile"],
            "artifical_set": result["qos_profile"]
        }
        return result


    def get_required_si_deployment(self, required_si):
        self._log.debug("Getting the deployment for required ServiceInstance {}".format(required_si.SHORT_NAME))
        result = super().get_required_si_deployment(required_si)
        result["methods_qos"] = {
            "artifical_method": result["qos_profile"]
        }
        result["fields_getset_qos"] = {
            "artifical_get": result["qos_profile"],
            "artifical_set": result["qos_profile"]
        }
        return result

