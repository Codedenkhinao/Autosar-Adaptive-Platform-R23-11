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

from generator.parser.tree_helper import get_element_or_die, get_element_or_none, int_or_unmodified
from generator.intermediate_model.communication_management.ara_com_deployment.dds.event_deployment import EventDeployment
from generator.intermediate_model.communication_management.ara_com_deployment.dds.method_deployment import MethodDeployment
from generator.intermediate_model.communication_management.ara_com_deployment.dds.field_deployment import FieldDeployment
from generator.parser.tree_helper import short_name, to_list

import logging

class DdsServiceDeploymentBuilder():

    def __init__(self, arxml_root):
        self._log = logging.getLogger(__name__)
        self.arxml_root = arxml_root


    def _get_protocols(self, ar_depl):
        result = []
        for protocol in get_element_or_die(ar_depl, "TRANSPORT-PROTOCOLS").find_elements_of_type("TRANSPORT-PROTOCOL"):
            result.append(str(protocol))
        assert len(result) != 0, "Need at least one TRANSPORT-PROTOCOL for " + ar_depl.get_fqn()
        return result


    def _get_event_deployment(self, ar_event_depl):
        self._log.trace("Getting event deployment for {}".format(ar_event_depl.get_fqn()))
        return {
            "name" : ar_event_depl.get_fqn(),
            "topic" : get_element_or_die(ar_event_depl, "TOPIC-NAME"),
            "protocols" : self._get_protocols(ar_event_depl)
        }


    def _get_field_deployment(self, ar_field_depl):
        self._log.trace("Getting field deployment for {}".format(ar_field_depl.get_fqn()))
        result = {"getter": {}, "setter": {}, "notifier": {}}
        ar_getter = get_element_or_none(ar_field_depl, "GET")
        if ar_getter is not None:
            result['getter'] = self._get_method_deployment(ar_getter)

        ar_setter = get_element_or_none(ar_field_depl, "SET")
        if ar_setter is not None:
            result['setter'] = self._get_method_deployment(ar_setter)

        ar_notifier = get_element_or_none(ar_field_depl, "NOTIFIER")
        if ar_notifier is not None:
            result['notifier'] = self._get_event_deployment(ar_notifier)

        return result


    def _get_request_topic(self, ar_method_depl):
        ar_rpc_ref = get_element_or_die(ar_method_depl, "DDS-RPC-SERVICE-REF")
        ar_rpc = self.arxml_root.find_referable(ar_rpc_ref.text)
        return get_element_or_die(ar_rpc, "REQUEST-TOPIC-NAME").text


    def _get_reply_topic(self, ar_method_depl):
        ar_rpc_ref = get_element_or_die(ar_method_depl, "DDS-RPC-SERVICE-REF")
        ar_rpc = self.arxml_root.find_referable(ar_rpc_ref.text)
        return get_element_or_die(ar_rpc, "REPLY-TOPIC-NAME").text


    def _get_method_deployment(self, ar_method_depl):
        self._log.trace("Getting the method deployment for {}".format(ar_method_depl.get_fqn()))
        return {
            "name" : ar_method_depl.get_fqn(),
            "protocols" : self._get_protocols(ar_method_depl),
            "request_topic" : self._get_request_topic(ar_method_depl),
            "reply_topic" : self._get_reply_topic(ar_method_depl)
        }


    def get_instance_deployment(self, ar_si):
        self._log.debug("Getting the Instance Deployment for SERVICE-INSTANCE {}".format(ar_si.get_fqn()))
        result = {
            "service_id" : str(get_element_or_die(ar_si, "SERVICE-INTERFACE-ID")),
            "events" : {}, "methods" : {}, "fields" : {}
        }

        ar_dds_event_deployments = get_element_or_none(ar_si, "EVENT-DEPLOYMENTS/DDS-EVENT-DEPLOYMENT")
        ar_dds_event_deployments = to_list(ar_dds_event_deployments)
        for ar_ed in ar_dds_event_deployments:
            key = get_element_or_die(ar_ed, "EVENT-REF").text
            assert key not in result["events"], (
                "Multiple deployments for event {}\n"
                "Second one at {}"
            ).format(key, ar_ed.get_fqn())
            result["events"][key] = self._get_event_deployment(ar_ed)

        ar_dds_method_deployments = get_element_or_none(ar_si, "METHOD-DEPLOYMENTS/DDS-METHOD-DEPLOYMENT")
        ar_dds_method_deployments = to_list(ar_dds_method_deployments)
        for ar_md in ar_dds_method_deployments:
            key = get_element_or_die(ar_md, "METHOD-REF").text
            assert key not in result["methods"], (
                "Multiple deployments for method {}\n"
                "Second one at {}"
            ).format(key, ar_md.get_fqn())
            result["methods"][key] = self._get_method_deployment(ar_md)

        ar_dds_field_deployments = get_element_or_none(ar_si, "FIELD-DEPLOYMENTS/DDS-FIELD-DEPLOYMENT")
        ar_dds_field_deployments = to_list(ar_dds_field_deployments)
        for ar_fd in ar_dds_field_deployments:
            key = get_element_or_die(ar_fd, "FIELD-REF").text
            assert key not in result["fields"], (
                "Multiple deployments for field {}\n"
                "Second one at {}"
            ).format(key, ar_fd.get_fqn())
            result["fields"][key] = self._get_field_deployment(ar_fd)

        return result


    def get_provided_si_deployment(self, provided_si):
        self._log.debug("Getting the deployment of PROVIDED-SERVICE-INSTANCE {}".format(provided_si.SHORT_NAME))
        qos_profile = get_element_or_none(provided_si, "QOS-PROFILE")
        instance_id = get_element_or_none(provided_si, "SERVICE-INSTANCE-ID")
        domain_id = get_element_or_none(provided_si, "DOMAIN-ID")
        ar_events_qos = get_element_or_none(provided_si, "EVENT-QOS-PROPSS")
        events_qos = {}
        if ar_events_qos is not None:
            events_qos = {
                property.EVENT_REF : property.QOS_PROFILE
                for property in ar_events_qos.find_elements_of_type('DDS-EVENT-QOS-PROPS')
            }
        ar_methods_qos = get_element_or_none(provided_si, "METHOD-QOS-PROPSS")
        methods_qos = {}
        if ar_methods_qos is not None:
            methods_qos = {
                property.METHOD_REF : property.QOS_PROFILE
                for property in ar_methods_qos.find_elements_of_type('DDS-METHOD-QOS-PROPS')
            }
        ar_fields_get_set_qos = get_element_or_none(provided_si, "FIELD-GET-SET-QOS-PROPSS")
        fields_get_set_qos = {}
        if ar_fields_get_set_qos is not None:
            fields_get_set_qos = {
                property.FIELD_REF : property.QOS_PROFILE
                for property in ar_fields_get_set_qos.find_elements_of_type('DDS-FIELD-QOS-PROPS')
            }
        ar_fields_notifier_qos = get_element_or_none(provided_si, "FIELD-NOTIFIER-QOS-PROPSS")
        fields_notifier_qos = {}
        if ar_fields_notifier_qos is not None:
            fields_notifier_qos = {
                property.FIELD_REF : property.QOS_PROFILE
                for property in ar_fields_notifier_qos.find_elements_of_type('DDS-FIELD-QOS-PROPS')
            }

        return {
            "instance_id" : int_or_unmodified(instance_id),
            "domain_id" : domain_id,
            "qos_profile" : qos_profile,
            "events_qos" : events_qos,
            "methods_qos" : methods_qos,
            "fields_getset_qos" : fields_get_set_qos,
            "fields_notifier_qos" : fields_notifier_qos
        }


    def get_required_si_deployment(self, required_si):
        self._log.debug("Getting the deployment of REQUIRED-SERVICE-INSTANCE {}".format(required_si.SHORT_NAME))
        qos_profile = get_element_or_none(required_si, "QOS-PROFILE")
        instance_id = get_element_or_none(required_si, "REQUIRED-SERVICE-INSTANCE-ID")
        domain_id = get_element_or_none(required_si, "DOMAIN-ID")
        ar_events_qos = get_element_or_none(required_si, "EVENT-QOS-PROPSS")
        events_qos = {}
        if ar_events_qos is not None:
            events_qos = {
                property.EVENT_REF : property.QOS_PROFILE
                for property in ar_events_qos.find_elements_of_type('DDS-EVENT-QOS-PROPS')
            }
        ar_methods_qos = get_element_or_none(required_si, "METHOD-QOS-PROPSS")
        methods_qos = {}
        if ar_methods_qos is not None:
            methods_qos = {
                property.METHOD_REF : property.QOS_PROFILE
                for property in ar_methods_qos.find_elements_of_type('DDS-METHOD-QOS-PROPS')
            }
        ar_fields_get_set_qos = get_element_or_none(required_si, "FIELD-GET-SET-QOS-PROPSS")
        fields_get_set_qos = {}
        if ar_fields_get_set_qos is not None:
            fields_get_set_qos = {
                property.FIELD_REF : property.QOS_PROFILE
                for property in ar_fields_get_set_qos.find_elements_of_type('DDS-FIELD-QOS-PROPS')
            }
        ar_fields_notifier_qos = get_element_or_none(required_si, "FIELD-NOTIFIER-QOS-PROPSS")
        fields_notifier_qos = {}
        if ar_fields_notifier_qos is not None:
            fields_notifier_qos = {
                property.FIELD_REF : property.QOS_PROFILE
                for property in ar_fields_notifier_qos.find_elements_of_type('DDS-FIELD-QOS-PROPS')
            }
        
        blacklisted_versions = self._get_blacklisted_versions(required_si)

        return {
            "instance_id" : int_or_unmodified(instance_id),
            "domain_id" : domain_id,
            "qos_profile" : qos_profile,
            "events_qos" : events_qos,
            "methods_qos" : methods_qos,
            "fields_getset_qos" : fields_get_set_qos,
            "fields_notifier_qos" : fields_notifier_qos,
            "blacklisted_versions" : blacklisted_versions
        }


    def _create_event_deployment(self, depl, events_qos):
        if not depl: return None
        ret_val = EventDeployment()
        ret_val.topic = str(
            depl['topic'])
        for proto in depl["protocols"]:
            ret_val.add_transport_protocol(proto)
        if depl['name'] in events_qos:
            ret_val.qos_profile = events_qos[depl['name']]
        return ret_val


    def _create_method_deployment(self, depl, methods_qos):
        if not depl: return None
        ret_val = MethodDeployment(depl["request_topic"], depl["reply_topic"])
        for proto in depl["protocols"]:
            ret_val.add_transport_protocol(proto)
        if depl['name'] in methods_qos:
            ret_val.qos_profile = methods_qos[depl['name']]
        return ret_val


    def _populate_method_deployment(self, methods, method_deployment, methods_qos):
        for method_fqn, method_depl in method_deployment.items():
            method_name = short_name(method_fqn)
            for method in methods:
                self._log.debug("Populating the Method Deployment for Method {}".format(method_name))
                if method.name == method_name:
                    method.deployment = self._create_method_deployment(method_depl, methods_qos)


    def _populate_event_deployment(self, events, event_deployment, events_qos):
        for event_fqn, event_depl in event_deployment.items():
            event_name = short_name(event_fqn)
            for event in events:
                self._log.debug("Populating the Event Deployment for Event {}".format(event_name))
                if event.name == event_name:
                    event.event_deployment = self._create_event_deployment(event_depl, events_qos)


    def _populate_field_deployment(self, fields, field_deployment, fields_getset_qos, fields_notifier_qos):
        for field_fqn, field_depl in field_deployment.items():
            field_name = short_name(field_fqn)
            for field in fields:
                self._log.debug("Populating the Field Deployment for Field {}".format(field_name))
                if field.name == field_name:
                    field_deployment = FieldDeployment()
                    field_deployment.getter = \
                        self._create_method_deployment(field_depl['getter'], fields_getset_qos)
                    field_deployment.setter = \
                        self._create_method_deployment(field_depl['setter'], fields_getset_qos)
                    field_deployment.notifier = \
                        self._create_event_deployment(field_depl['notifier'], fields_notifier_qos)
                    field.deployment = field_deployment


    def populate_deployment(self, service, deployment):
        self._log.info("Populating the Service Deployment for Service {}".format(service))
        if deployment.required:
            self._populate_event_deployment(
                service.events, deployment.required['events'], deployment.required['events_qos'])
            self._populate_method_deployment(
                service.methods, deployment.required['methods'], deployment.required['methods_qos'])
            self._populate_field_deployment(
                service.fields, deployment.required['fields'],
                deployment.required['fields_getset_qos'], deployment.required['fields_notifier_qos'])
        elif deployment.provided:
            self._populate_event_deployment(
                service.events, deployment.provided['events'], deployment.provided['events_qos'])
            self._populate_method_deployment(
                service.methods, deployment.provided['methods'], deployment.provided['methods_qos'])
            self._populate_field_deployment(
                service.fields, deployment.provided['fields'],
                deployment.provided['fields_getset_qos'], deployment.provided['fields_notifier_qos'])

    def _get_blacklisted_versions(self, required_si):
        self._log.debug("Getting the blacklisted versions for the REQUIRED-SERVICE-INSTANCE {}"
                        .format(required_si.get_fqn()))
        ar_blacklisted_versions = get_element_or_none(required_si, "BLACKLISTED-VERSIONS/DDS-SERVICE-VERSION")
        blacklisted_versions = []
        if ar_blacklisted_versions is not None:
            for ar_bv in ar_blacklisted_versions:
                major = get_element_or_die(ar_bv, "MAJOR-VERSION") # multiplicity: 1
                minor = get_element_or_die(ar_bv, "MINOR-VERSION") # multiplicity: 1
                version = {"major": major, "minor": minor}
                self._log.info("Blacklisted version {} for REQUIRED-SERVICE-INSTANCE {} found."
                               .format(version, required_si.get_fqn()))
                blacklisted_versions.append(version)
        return blacklisted_versions
