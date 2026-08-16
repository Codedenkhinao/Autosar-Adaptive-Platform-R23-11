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
import logging
from generator.intermediate_model.communication_management.ara_com_deployment.someip.event_deployment \
    import EventDeployment
from generator.intermediate_model.communication_management.ara_com_deployment.someip.method_deployment \
    import MethodDeployment
from generator.intermediate_model.communication_management.ara_com_deployment.someip.field_deployment \
    import FieldDeployment
from generator.intermediate_model.communication_management.ara_com_deployment.someip.event_group_deployment \
    import EventGroupDeployment
from generator.parser.tree_helper import short_name, get_element_or_die, get_element_or_none, to_milliseconds, to_list, positive_int, int_or_unmodified


class SomeIpServiceDeploymentBuilder():
    """
    Handles parsing the ARXML part, related to someip network binding.
    """

    def __init__(self, model):
        self.model = model
        self._log = logging.getLogger(__name__)


    # @uptrace{constr_3408}
    @staticmethod
    def _valid_someip_event_id(ar_event_depl, processed_events):
        event_id = positive_int(get_element_or_die(ar_event_depl, "EVENT-ID"))
        assert event_id < 32768, ("Events in some/ip must have event id < 0x8000 (32768), "
            "event {} has id {}").format(ar_event_depl.get_fqn(), event_id)
        assert event_id not in processed_events, ("Duplicate ID {} for event {}").format(event_id, ar_event_depl.get_fqn())
        processed_events.append(event_id)
        return event_id | 0x8000


    # @uptrace{constr_3409}
    @staticmethod
    def _valid_someip_method_id(ar_method_depl, processed_methods):
        method_id = positive_int(get_element_or_die(ar_method_depl, "METHOD-ID"))
        assert method_id < 32768, ("Methods in some/ip must have event id < 0x8000 (32768), "
            "method {} has id {}").format(ar_method_depl.get_fqn(), method_id)
        assert method_id not in processed_methods, ("Duplicate ID {} for method {}").format(method_id, ar_method_depl.get_fqn())
        processed_methods.append(method_id)
        return method_id


    @staticmethod
    def _valid_someip_transport(ar_depl):
        proto = get_element_or_die(ar_depl, "TRANSPORT-PROTOCOL").text
        assert proto in ["UDP", "TCP"], ("Allowed protocols are UDP and TCP, "
            "deployment {} has protocol {}").format(ar_depl.get_fqn(), proto)
        return proto


    @staticmethod
    def _valid_someip_serializer(ar_depl):
        serializer = get_element_or_die(ar_depl, "SERIALIZER").text
        assert serializer in ["SOMEIP", "SIGNAL-BASED"], ("Allowed serializer are SOMEIP and SIGNAL-BASED, "
            "deployment {} has serializer {}").format(ar_depl.get_fqn(), serializer)
        return serializer


    @staticmethod
    def _get_event_deployment(ar_event_depl, processed_events):
        """
        Extract someip event deployment information, will be returned as
        a dict with information
        """
        return {
            "name": ar_event_depl.get_fqn(),
            "id": SomeIpServiceDeploymentBuilder._valid_someip_event_id(ar_event_depl, processed_events),
            "proto": SomeIpServiceDeploymentBuilder._valid_someip_transport(ar_event_depl),
            "serializer": SomeIpServiceDeploymentBuilder._valid_someip_serializer(ar_event_depl)
        }

    @staticmethod
    def _get_field_deployment(ar_field_depl, processed_events, processed_methods):
        """
        Extract someip field deployment information, will be returned as
        a dict with information
        """
        result = {"getter": {}, "setter": {}, "notifier": {}}
        ar_getter = get_element_or_none(ar_field_depl, "GET")
        if ar_getter is not None:
            result["getter"] = {
                "name": get_element_or_die(ar_getter, "SHORT-NAME"),
                "id": SomeIpServiceDeploymentBuilder._valid_someip_method_id(ar_getter, processed_methods),
                "proto": SomeIpServiceDeploymentBuilder._valid_someip_transport(ar_getter)
            }
        ar_setter = get_element_or_none(ar_field_depl, "SET")
        if ar_setter is not None:
            result["setter"] = {
                "name": get_element_or_die(ar_setter, "SHORT-NAME"),
                "id": SomeIpServiceDeploymentBuilder._valid_someip_method_id(ar_setter, processed_methods),
                "proto": SomeIpServiceDeploymentBuilder._valid_someip_transport(ar_setter)
            }

        ar_notifier = get_element_or_none(ar_field_depl, "NOTIFIER")
        if ar_notifier is not None:
            result["notifier"] = {
                "name": ar_notifier.get_fqn(),
                "id": SomeIpServiceDeploymentBuilder._valid_someip_event_id(ar_notifier, processed_events),
                "proto": SomeIpServiceDeploymentBuilder._valid_someip_transport(ar_notifier)
            }
        return result

    @staticmethod
    def _get_method_deployment(ar_method_depl, processed_methods):
        """
        Extract someip method deployment information, will be returned as
        a dict with information
        """
        result = {
            "name": get_element_or_die(ar_method_depl, "SHORT-NAME"),
            "id": SomeIpServiceDeploymentBuilder._valid_someip_method_id(ar_method_depl, processed_methods),
            "proto": SomeIpServiceDeploymentBuilder._valid_someip_transport(ar_method_depl)
        }
        return result

    @staticmethod
    def _get_eventgrps_deployment(ar_event_groups, events_deployment, fields_deployment):
        """
        Extract someip event group deployment information, will be returned
        as a dict with information
        """

        if ar_event_groups is None:
            return {}

        event_group_depls = ar_event_groups.find_elements_of_type("SOMEIP-EVENT-GROUP")
        result = {"event_groups": collections.OrderedDict()}
        for event_group in event_group_depls:
            fqn = event_group.get_fqn()
            result["event_groups"][fqn] = {
                "id": event_group.EVENT_GROUP_ID,
                "events": [],
                "triggers": []
            }
            event_refs = event_group.find_elements_of_type("EVENT-REF", DEST="SOMEIP-EVENT-DEPLOYMENT")
            for event_ref in event_refs:
                for _, depl in events_deployment.items():
                    if depl["name"] == event_ref:
                        result["event_groups"][fqn]["events"].append(depl["id"])
                        break
                for _, depl in fields_deployment.items():
                    if depl:
                        notifier_depl = depl["notifier"]
                        if (notifier_depl and
                                notifier_depl["name"] == event_ref):
                            result["event_groups"][fqn]["events"].append(notifier_depl["id"])
                            break

        return result

    def get_instance_deployment(self, ar_si):
        """
        Extract someip deployment information, will be returned as a
        dict with information
        """
        processed_events = []
        processed_methods = []
        result = {
            "service_id": get_element_or_die(ar_si, "SERVICE-INTERFACE-ID"),
            "events": {}, "methods": {}, "fields": {}, "event_groups": {}, "triggers": {},
            "service_major_version": get_element_or_none(ar_si, "SERVICE-INTERFACE-VERSION/MAJOR-VERSION"),
            "service_minor_version": get_element_or_none(ar_si, "SERVICE-INTERFACE-VERSION/MINOR-VERSION")
        }
        event_group_depls = {"event_groups": {}}

        ar_someip_event_deployments = get_element_or_none(ar_si, "EVENT-DEPLOYMENTS/SOMEIP-EVENT-DEPLOYMENT")
        ar_someip_event_deployments = to_list(ar_someip_event_deployments)
        for ar_ed in ar_someip_event_deployments:
            if get_element_or_none(ar_ed, "EVENT-REF") is not None:
                key = get_element_or_die(ar_ed, "EVENT-REF").text
                assert key not in result["events"], (
                    "Multiple deployments for event {}\n"
                    "Second one at {}"
                ).format(key, ar_ed.get_fqn())
                result["events"][key] = self._get_event_deployment(ar_ed, processed_events)

        ar_someip_field_deployments = get_element_or_none(ar_si, "FIELD-DEPLOYMENTS/SOMEIP-FIELD-DEPLOYMENT")
        ar_someip_field_deployments = to_list(ar_someip_field_deployments)
        for ar_fd in ar_someip_field_deployments:
            key = get_element_or_die(ar_fd, "FIELD-REF").text
            assert key not in result["fields"], (
                "Multiple deployments for field {}\n"
                "Second one at {}"
            ).format(key, ar_fd.get_fqn())
            result["fields"][key] = self._get_field_deployment(ar_fd, processed_events, processed_methods)

        ar_someip_method_deployments = get_element_or_none(ar_si, "METHOD-DEPLOYMENTS/SOMEIP-METHOD-DEPLOYMENT")
        ar_someip_method_deployments = to_list(ar_someip_method_deployments)
        for ar_md in ar_someip_method_deployments:
            key = get_element_or_die(ar_md, "METHOD-REF").text
            assert key not in result["methods"], (
                "Multiple deployments for method {}\n"
                "Second one at {}"
            ).format(key, ar_md.get_fqn())
            result["methods"][key] = self._get_method_deployment(ar_md, processed_methods)

        event_group_depls = self._get_eventgrps_deployment(
            get_element_or_none(ar_si, "EVENT-GROUPS"),
            result["events"],
            result["fields"]
        )

        result = {**result, **event_group_depls}
        return result


    def get_provided_si_deployment(self, provided_si):
        """
        Extract provided someip deployment information, will be returned as a
        dict with information
        """
        sd_config_ref = get_element_or_none(provided_si, "SD-SERVER-CONFIG-REF")
        sd_config = self.model.find_referable(str(sd_config_ref)) \
            if sd_config_ref is not None else None
        initial_offer = get_element_or_none(sd_config, "INITIAL-OFFER-BEHAVIOR")
        initial_delay_max = get_element_or_none(initial_offer, "INITIAL-DELAY-MAX-VALUE")
        initial_delay_min = get_element_or_none(initial_offer, "INITIAL-DELAY-MIN-VALUE")
        base_delay = get_element_or_none(initial_offer, "INITIAL-REPETITIONS-BASE-DELAY")
        initial_repetitions_max = get_element_or_none(initial_offer, "INITIAL-REPETITIONS-MAX")
        offer_cyclic_delay = get_element_or_none(sd_config, "OFFER-CYCLIC-DELAY")
        service_offer_time_to_live = get_element_or_none(sd_config, "SERVICE-OFFER-TIME-TO-LIVE")
        request_response_delay_max = get_element_or_none(sd_config, "REQUEST-RESPONSE-DELAY/MAX-VALUE")
        request_response_delay_min = get_element_or_none(sd_config, "REQUEST-RESPONSE-DELAY/MIN-VALUE")
        instance_id = get_element_or_none(provided_si, "SERVICE-INSTANCE-ID")

        result = {
            "sd_config": {
                "initial_delay_max": to_milliseconds(initial_delay_max),
                "initial_delay_min": to_milliseconds(initial_delay_min),
                "initial_repetitions_base_delay": to_milliseconds(base_delay),
                "initial_repetitions_max": initial_repetitions_max,
                "cyclic_delay": to_milliseconds(offer_cyclic_delay),
                "ttl": service_offer_time_to_live,
                "request_response_delay_max": to_milliseconds(request_response_delay_max),
                "request_response_delay_min": to_milliseconds(request_response_delay_min)
            },
            "instance_id": int_or_unmodified(instance_id)
        }

        return result


    def get_required_si_deployment(self, required_si):
        """
        Extract required someip deployment information, will be returned as a
        dict with information
        """
        sd_config_ref = get_element_or_none(required_si, "SD-CLIENT-CONFIG-REF")
        sd_config = self.model.find_referable(str(sd_config_ref)) \
            if sd_config_ref is not None else None
        service_find_time_to_live = get_element_or_none(sd_config, "SERVICE-FIND-TIME-TO-LIVE")
        initial_offer = get_element_or_none(sd_config, "INITIAL-FIND-BEHAVIOR")
        base_delay = get_element_or_none(initial_offer, "INITIAL-REPETITIONS-BASE-DELAY")
        initial_delay_max = get_element_or_none(initial_offer, "INITIAL-DELAY-MAX-VALUE")
        initial_delay_min = get_element_or_none(initial_offer, "INITIAL-DELAY-MIN-VALUE")
        initial_repetitions_max = get_element_or_none(initial_offer, "INITIAL-REPETITIONS-MAX")
        instance_id = get_element_or_none(required_si, "REQUIRED-SERVICE-INSTANCE-ID")
        required_minimum_minor_version =  self._get_required_minimum_minor_version(required_si)
        version_driven_find_behavior = self._get_version_driven_find_behavior(required_si)
        blacklisted_versions = self._get_blacklisted_versions(required_si)

        result = {
            "sd_config": {
                "initial_delay_max": to_milliseconds(initial_delay_max),
                "initial_delay_min": to_milliseconds(initial_delay_min),
                "initial_repetitions_base_delay": to_milliseconds(base_delay),
                "initial_repetitions_max": initial_repetitions_max,
                "ttl": service_find_time_to_live
            },
            "instance_id": int_or_unmodified(instance_id),
            "required_minimum_minor_version": required_minimum_minor_version,
            "version_driven_find_behavior": version_driven_find_behavior,
            "blacklisted_versions": blacklisted_versions
        }

        return result


    def get_net_ports_config(self, ar_instance_mapping):
        """
        Get network port config information, will be returned as a dict
        with information
        """
        ports_config = {}
        ar_tcp_port = get_element_or_none(ar_instance_mapping, "TCP-PORT")
        ar_udp_port = get_element_or_none(ar_instance_mapping, "UDP-PORT")
        if ar_tcp_port is not None:
            ports_config["tcp"] = ar_tcp_port
        if ar_udp_port is not None:
            ports_config["udp"] = ar_udp_port
        return ports_config

    def _populate_eventgrp_deployment(self, service_deployment, event_group_depls):
        """Populate an event group deployment"""
        for event_group_depl_dict in event_group_depls.values():
            event_group_id = int(event_group_depl_dict["id"])
            event_group_deployment = EventGroupDeployment(event_group_id)
            service_deployment.add_event_group_deployment(
                event_group_deployment)
            for event in event_group_depl_dict["events"]:
                event_group_deployment.add_event(int(event))


    def _populate_event_deployment(self, events, event_deployment):
        """Populate an event deployment"""
        for event_fqn, event_depl in event_deployment.items():
            event_name = short_name(event_fqn)
            for event in events:
                if event.name == event_name:
                    event.event_deployment = EventDeployment()
                    event.event_deployment.deployment_id = int(
                        event_depl["id"])
                    event.event_deployment.proto = event_depl["proto"]
                    event.event_deployment.serializer = event_depl["serializer"]


    def _populate_method_deployment(self, methods, method_deployment):
        """Populate a method deployment"""
        for method_fqn, method_depl in method_deployment.items():
            method_name = short_name(method_fqn)
            for method in methods:
                if method.name == method_name:
                    method.deployment = MethodDeployment()
                    method.deployment.deployment_id = method_depl["id"]
                    method.deployment.proto = method_depl["proto"]

    def _populate_field_deployment(self, fields, field_deployment):
        """Populate a field deployment"""
        for field_fqn, field_depl in field_deployment.items():
            field_name = short_name(field_fqn)
            field_getter = field_depl["getter"]
            field_setter = field_depl["setter"]
            field_notifier = field_depl["notifier"]
            for field in fields:
                if field.name == field_name:
                    field.deployment = FieldDeployment()
                    field.deployment["getter"] = field_getter
                    field.deployment["setter"] = field_setter
                    field.deployment["notifier"] = field_notifier

    def populate_deployment(self, service, deployment):
        """Populate a service deployment"""
        if deployment.required:
            self._populate_event_deployment(
                service.events, deployment.required["events"])
            self._populate_method_deployment(
                service.methods, deployment.required["methods"])
            self._populate_field_deployment(
                service.fields, deployment.required["fields"])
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
            self._populate_eventgrp_deployment(
                deployment,
                deployment.provided["event_groups"])
    
    def _get_required_minimum_minor_version(self, required_si):
        required_minimum_minor_version = get_element_or_none(required_si, "REQUIRED-MINOR-VERSION")
        return required_minimum_minor_version

    def _get_version_driven_find_behavior(self, required_si):
        version_driven_find_behavior = get_element_or_none(required_si, "VERSION-DRIVEN-FIND-BEHAVIOR")
        return version_driven_find_behavior

    def _get_blacklisted_versions(self, required_si):
        ar_blacklisted_versions = get_element_or_none(required_si, "BLACKLISTED-VERSIONS/SOMEIP-SERVICE-VERSION")
        ar_blacklisted_versions = to_list(ar_blacklisted_versions)

        blacklisted_versions = []
        for ar_bv in ar_blacklisted_versions:
            major = get_element_or_none(ar_bv, "MAJOR-VERSION") # multiplicity: 0..1
            minor = get_element_or_die(ar_bv, "MINOR-VERSION")  # multiplicity: 1
            version = {"major": major, "minor": minor}
            blacklisted_versions.append(version)
        return blacklisted_versions

