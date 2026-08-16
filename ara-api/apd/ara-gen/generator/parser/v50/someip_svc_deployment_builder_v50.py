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
SOMEIP service deployment builder class.
"""

# pylint: disable=too-many-lines,too-many-public-methods
import collections

from generator.parser.someip_svc_deployment_builder import SomeIpServiceDeploymentBuilder
from generator.parser.tree_helper import get_element_or_none, get_element_or_die, to_list, short_name
from generator.intermediate_model.communication_management.ara_com_deployment.someip.event_deployment \
    import EventDeployment
from generator.intermediate_model.communication_management.ara_com_deployment.someip.event_group_deployment \
    import EventGroupDeployment

class SomeIpServiceDeploymentBuilder_v50(SomeIpServiceDeploymentBuilder):
    """
    Handles parsing the ARXML part, related to someip network binding.
    """

    def get_net_ports_config(self, ar_instance_mapping):
        """
        Get network port config information, will be returned as a dict
        with information
        """
        self._log.debug("Getting port numbers from InstanceMapping {}"
                        .format(ar_instance_mapping.get_fqn()))
        ports_config = {}
        ar_tcp_port = get_element_or_none(ar_instance_mapping, "TCP-PORT-REF")
        ar_udp_port = get_element_or_none(ar_instance_mapping, "UDP-PORT-REF")
        if ar_tcp_port is not None:
            ports_config["tcp"] = self.get_tcp_port(ar_tcp_port)
        if ar_udp_port is not None:
            ports_config["udp"] = self.get_udp_port(ar_udp_port)
        return ports_config

    def get_udp_port(self, ar_udp_port):
        self._log.debug("Getting the port number for UDP port {}".format(str(ar_udp_port)))
        appEndpoint = self.model.find_referable(str(ar_udp_port))
        return get_element_or_none(appEndpoint, "TP-CONFIGURATION/UDP-TP/UDP-TP-PORT/PORT-NUMBER")

    def get_tcp_port(self, ar_tcp_port):
        self._log.debug("Getting the port number for TCP port {}".format(str(ar_tcp_port)))
        appEndpoint = self.model.find_referable(str(ar_tcp_port))
        return get_element_or_die(appEndpoint, "TP-CONFIGURATION/TCP-TP/TCP-TP-PORT/PORT-NUMBER")

    def get_instance_deployment(self, ar_si):
        """
        Extract someip deployment information, will be returned as a
        dict with information
        """
        result = super().get_instance_deployment(ar_si)
        processed_triggers = []

        ar_someip_event_deployments = get_element_or_none(ar_si, "EVENT-DEPLOYMENTS/SOMEIP-EVENT-DEPLOYMENT")
        ar_someip_event_deployments = to_list(ar_someip_event_deployments)
        for ar_ed in ar_someip_event_deployments:
            if get_element_or_none(ar_ed, "TRIGGER-REF") is not None:
                key = get_element_or_die(ar_ed, "TRIGGER-REF").text
                assert key not in result["triggers"], (
                    "Multiple deployments for trigger {}\n"
                    "Second one at {}"
                ).format(key, ar_ed.get_fqn())
                result["triggers"][key] = self._get_event_deployment(ar_ed, processed_triggers)

        event_group_depls = get_element_or_none(ar_si, "EVENT-GROUPS")
        if event_group_depls is not None:
            event_group_depls = event_group_depls.find_elements_of_type("SOMEIP-EVENT-GROUP")
            for event_group in event_group_depls:
                fqn = event_group.get_fqn()
                event_refs = event_group.find_elements_of_type("EVENT-REF", DEST="SOMEIP-EVENT-DEPLOYMENT")
                for event_ref in event_refs:
                    for _, depl in result["triggers"].items():
                        if depl["name"] == event_ref:
                            result["event_groups"][fqn]["triggers"].append(depl["id"])
                            break

        result = {**result}
        return result


    def _populate_trigger_deployment(self, triggers, event_deployment):
        """Populate an event deployment"""
        for trigger_fqn, trigger_depl in event_deployment.items():
            trigger_name = short_name(trigger_fqn)
            for trigger in triggers:
                if trigger.name == trigger_name:
                    trigger.event_deployment = EventDeployment()
                    trigger.event_deployment.deployment_id = int(
                        trigger_depl["id"])
                    trigger.event_deployment.proto = trigger_depl["proto"]


    def populate_deployment(self, service, deployment):
        """Populate a service deployment"""
        if deployment.required:
            self._populate_event_deployment(
                service.events, deployment.required["events"])
            self._populate_method_deployment(
                service.methods, deployment.required["methods"])
            self._populate_field_deployment(
                service.fields, deployment.required["fields"])
            self._populate_trigger_deployment(
                service.triggers, deployment.required["triggers"])
            self._populate_eventgrp_deployment(
                deployment,
                deployment.required["event_groups"])
        elif deployment.provided:
            self._populate_event_deployment(
                service.events, deployment.provided["events"])
            self._populate_method_deployment(
                service.methods, deployment.provided["methods"])
            self._populate_field_deployment(
                service.fields, deployment.provided["fields"])
            self._populate_trigger_deployment(
                service.triggers, deployment.provided["triggers"])
            self._populate_eventgrp_deployment(
                deployment,
                deployment.provided["event_groups"])

    def _populate_eventgrp_deployment(self, service_deployment, event_group_depls):
        """Populate an event group deployment"""
        for event_group_depl_dict in event_group_depls.values():
            event_group_id = int(event_group_depl_dict["id"])
            event_group_deployment = EventGroupDeployment(event_group_id)
            service_deployment.add_event_group_deployment(
                event_group_deployment)
            for trigger in event_group_depl_dict["triggers"]:
                event_group_deployment.add_trigger(int(trigger))
            for event in event_group_depl_dict["events"]:
                event_group_deployment.add_event(int(event))

