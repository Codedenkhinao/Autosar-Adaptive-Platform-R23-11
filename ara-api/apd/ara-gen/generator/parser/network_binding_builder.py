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

# pylint: disable=too-many-lines,too-many-public-methods
import logging

from generator.intermediate_model.communication_management.ara_com_deployment.\
    someip.someip_service_deployment import SomeIpServiceDeployment  # noqa
from generator.intermediate_model.communication_management.ara_com_deployment.\
    user_defined.user_defined_service_deployment import UserDefinedServiceDeployment  # noqa
from generator.intermediate_model.communication_management.ara_com_deployment.dds.\
    dds_service_deployment import DdsServiceDeployment  # noqa
from generator.parser.someip_svc_deployment_builder import SomeIpServiceDeploymentBuilder
from generator.parser.dds_deployment_builder import DdsServiceDeploymentBuilder
from generator.parser.user_defined_svc_deployment_builder import UserDefinedServiceDeploymentBuilder

from generator.parser.tree_helper import get_element_or_die, get_element_or_none, to_list, short_name


def is_instance_mapped_to_machine(mapping, ar_si_fqn):
    instance_refs = mapping.SERVICE_INSTANCE_REFS.find_elements_of_type(
        'SERVICE-INSTANCE-REF')
    for instance in instance_refs:
        if str(instance) == ar_si_fqn:
            return True
    return False


class NetworkBindingBuilder():
    """
    Handles parsing the ARXML part, related to network binding, and provides service deployment objects.
    """

    def __init__(self, model):
        self._log = logging.getLogger(__name__)
        self.model = model

        self.someip_svc_deployment = SomeIpServiceDeploymentBuilder(self.model)
        self.dds_svc_deployment= DdsServiceDeploymentBuilder(self.model)
        self.user_defined_svc_deployment = UserDefinedServiceDeploymentBuilder()

    def _get_provided_ar_si_from_ar_port(self, ar_port_fqn):
        self._log.debug("Getting Provided ServiceInstances for port {}".format(ar_port_fqn))
        ar_si_to_app_endpoint_mappings = self.model.find_elements_of_type(
            'SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING',
            accept=lambda e: str(
                e.PORT_PROTOTYPE_IREF.TARGET_PORT_PROTOTYPE_REF) == ar_port_fqn)

        if ar_si_to_app_endpoint_mappings:
            endpoint_mapping = ar_si_to_app_endpoint_mappings[0]
            ar_process_design_refs = endpoint_mapping.find_elements_of_type(
                'PROCESS-REF', DEST='PROCESS-DESIGN')
            assert len(
                ar_process_design_refs) == 1, "Need exactly one PROCESS-REF " + \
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
            ar_process_design_refs = endpoint_mapping.find_elements_of_type(
                'PROCESS-REF', DEST='PROCESS-DESIGN')
            assert len(
                ar_process_design_refs) == 1, "Need exactly one PROCESS-REF " + \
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


    def _get_si_to_machine_mappings(self, ar_si_fqn):
        self._log.debug("Getting the SERVICE-INSTANCE-TO-MACHINE-MAPPINGs for SERIVCE-INSTANCE {}".format(ar_si_fqn))
        si_to_machine_mappings = self.model.find_elements_of_type(
            'SOMEIP-SERVICE-INSTANCE-TO-MACHINE-MAPPING',
            accept=lambda e: is_instance_mapped_to_machine(e, ar_si_fqn))
        if not si_to_machine_mappings:
            si_to_machine_mappings = self.model.find_elements_of_type(
                'DDS-SERVICE-INSTANCE-TO-MACHINE-MAPPING',
                accept=lambda e: is_instance_mapped_to_machine(e, ar_si_fqn))
        if not si_to_machine_mappings:
            si_to_machine_mappings = self.model.find_elements_of_type(
                'USER-DEFINED-SERVICE-INSTANCE-TO-MACHINE-MAPPING',
                accept=lambda e: is_instance_mapped_to_machine(e, ar_si_fqn))
        assert len(si_to_machine_mappings) == 1, \
            "Need exactly one " + \
            "SERVICE-INSTANCE-TO-MACHINE-MAPPING " + \
            "for SERVICE-INSTANCE: " + \
            ar_si_fqn
        return si_to_machine_mappings[0]


    def _get_service_instance_fqn(self, ar_endpoint_mapping):
        self._log.trace("Getting the SERVICE-INSTANCE FQN from mapping {}".format(ar_endpoint_mapping.SHORT_NAME))
        si_fqn = get_element_or_die(ar_endpoint_mapping, "SERVICE-INSTANCE-REF").text
        return si_fqn

    def _get_executable(self, ar_process):
        self._log.trace("Searching for EXECUTABLE referenced by Process {}".format(ar_process.get_fqn()))
        ar_executable_ref = get_element_or_die(ar_process, "EXECUTABLE-REF")
        ar_executable = self.model.find_referable(ar_executable_ref.text)
        return ar_executable

    def get_instance_specifier(self, ar_endpoint_mapping):
        self._log.debug("Getting InstanceSpecifier from MAPPING {}".format(ar_endpoint_mapping.get_fqn()))
        ar_port_ref = get_element_or_die(ar_endpoint_mapping, "PORT-PROTOTYPE-IREF/TARGET-PORT-PROTOTYPE-REF")
        ar_process_ref = get_element_or_die(ar_endpoint_mapping, "PROCESS-REF")
        ar_process = self.model.find_referable(ar_process_ref.text)
        ar_executable = self._get_executable(ar_process)
        ar_root = get_element_or_die(ar_executable, "ROOT-SW-COMPONENT-PROTOTYPE")

        ar_context_refs = get_element_or_none(ar_endpoint_mapping, "PORT-PROTOTYPE-IREF/CONTEXT-COMPONENT-PROTOTYPE-REF")
        ar_context_refs = to_list(ar_context_refs)
        hierarchy = ""
        for ar_context_ref in ar_context_refs:
            hierarchy += "/{}".format(short_name(ar_context_ref.text))

        result = "{}/{}{}/{}".format(ar_executable.SHORT_NAME, ar_root.SHORT_NAME, hierarchy, short_name(ar_port_ref.text))

        return result


    def _get_si_mappings(self, ar_si_to_app_endpoint_mappings):
        tags_for_provided_si = [
            "PROVIDED-SOMEIP-SERVICE-INSTANCE",
            "DDS-PROVIDED-SERVICE-INSTANCE",
            "PROVIDED-USER-DEFINED-SERVICE-INSTANCE"
        ]
        tags_for_required_si = [
            "REQUIRED-SOMEIP-SERVICE-INSTANCE",
            "DDS-REQUIRED-SERVICE-INSTANCE",
            "REQUIRED-USER-DEFINED-SERVICE-INSTANCE"
        ]

        result = {"provided": [], "required": []}
        for endpoint_mapping in ar_si_to_app_endpoint_mappings:
            si_ref = get_element_or_die(endpoint_mapping, "SERVICE-INSTANCE-REF")
            si_ref_destination = si_ref.get("DEST")
            mapping = {
                "si_fqn": self._get_service_instance_fqn(endpoint_mapping),
                "instance_specifier": self.get_instance_specifier(endpoint_mapping)
            }
            if si_ref_destination in tags_for_provided_si:
                result["provided"].append(mapping)
            if si_ref_destination in tags_for_required_si:
                result["required"].append(mapping)

        return result


    def get_si_mappings_from_ar_process(self, ar_process):
        self._log.debug("Getting ServiceInstances for process {}".format(
            ar_process.get_fqn()))
        result = {'provided' : [], 'required' : []}
        design_ref = get_element_or_none(ar_process, "DESIGN-REF")
        if design_ref is None:
            return result

        ar_proc_design = self.model.find_referable(str(design_ref))
        ar_si_to_app_endpoint_mappings = self.model.find_elements_of_type(
            'SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING',
            accept=lambda e: str(
                e.PROCESS_REF) == ar_proc_design.get_fqn())

        return self._get_si_mappings(ar_si_to_app_endpoint_mappings)
    

    def get_s2s_mappings_from_ar_process(self, ar_process):
        self._log.info("Getting the s2s mapping for process {}".format(ar_process.get_fqn()))

        result = {
            "service_instance_to_signal_mappings": [], 
            "signals": [], 
            "signal_to_pdus": []
        }

        ar_si2pp_mappings = self.model.find_elements_of_type(
            'SERVICE-INSTANCE-TO-PORT-PROTOTYPE-MAPPING',
            accept=lambda e: str(e.PROCESS_REF) == ar_process.get_fqn())
        
        if len(ar_si2pp_mappings) == 0:
            self._log.info("There's no service instance to port prototype mappings for process {}".format(ar_process.get_fqn()))
            return result
        
        ar_si2s_mappings = self.model.find_elements_of_type('SERVICE-INSTANCE-TO-SIGNAL-MAPPING')
        if len(ar_si2s_mappings) == 0:
            self._log.info("There's no service instane to signal mappings for process {}".format(ar_process.get_fqn()))
            return result
        
        ar_event_to_signal_triggering_mappings = []
        for ar_si2s_mapping in ar_si2s_mappings:
            for ar_si2pp_mapping in ar_si2pp_mappings:
                if ar_si2s_mapping.SERVICE_INSTANCE_REF == ar_si2pp_mapping.SERVICE_INSTANCE_REF:
                    ar_si_ref = get_element_or_none(ar_si2s_mapping, "SERVICE-INSTANCE-REF")
                    ar_si = self.model.find_referable(ar_si_ref.text)
                    ar_sid_ref = get_element_or_none(ar_si, "SERVICE-INTERFACE-DEPLOYMENT-REF")
                    ar_sid = self.model.find_referable(ar_sid_ref.text)

                    instance_id = get_element_or_none(ar_si, "SERVICE-INSTANCE-ID")
                    if instance_id is None:
                        instance_id = get_element_or_none(ar_si, "REQUIRED-SERVICE-INSTANCE-ID")

                    service_instance_to_signal_mapping = {
                        "name": ar_si2s_mapping.SHORT_NAME,
                        "instance_id": instance_id,
                        "service_id": ar_sid.SERVICE_INTERFACE_ID,
                        "event_element_mappings": []
                    }

                    event_mapping = {
                        "event_id": "",
                        "signal_names": []
                    }

                    ar_event_mappings = to_list(get_element_or_none(ar_si2s_mapping, "EVENT-ELEMENT-MAPPINGS/SIGNAL-BASED-EVENT-ELEMENT-TO-I-SIGNAL-TRIGGERING-MAPPING"))
                    for ar_event_mapping in ar_event_mappings:
                        event_id = ""
                        event_ref = get_element_or_none(ar_event_mapping, "DATA-PROTOTYPE-IN-SERVICE-INTERFACE-REF/DATA-PROTOTYPE-IREF/TARGET-DATA-PROTOTYPE-REF")
                        if event_ref is not None:
                            ar_event_deploys = to_list(get_element_or_none(ar_sid, "EVENT-DEPLOYMENTS/SOMEIP-EVENT-DEPLOYMENT"))
                            for ar_event_deploy in ar_event_deploys:
                                if event_ref == ar_event_deploy.EVENT_REF:
                                    event_id = ar_event_deploy.EVENT_ID
                                    break

                        if event_id is not "":
                            event_mapping["event_id"] = event_id

                        signal_triggering_ref = get_element_or_none(ar_event_mapping, "I-SIGNAL-TRIGGERING-REF")
                        arsignal_triggering = self.model.find_referable(signal_triggering_ref.text)
                        signal_ref = get_element_or_none(arsignal_triggering, "I-SIGNAL-REF")
                        if signal_ref is not None:
                            signal = self.model.find_referable(signal_ref.text)
                            event_mapping["signal_names"].append({ "name": signal.SHORT_NAME })
                        
                        ar_event_to_signal_triggering_mappings.append(ar_event_mapping)

                    if event_mapping["event_id"] is not "":
                        service_instance_to_signal_mapping["event_element_mappings"].append(event_mapping)
                    result["service_instance_to_signal_mappings"].append(service_instance_to_signal_mapping)
                    break
        
        if len(ar_event_to_signal_triggering_mappings) == 0:
            self._log.info("There's no event to signal triggering mappings for process {}".format(ar_process.get_fqn()))
            return result

        ar_signals = self.model.find_elements_of_type('I-SIGNAL')
        for ar_signal in ar_signals:
            signal = {
                "name": ar_signal.SHORT_NAME,
                "data_type_policy": self.get_data_type_policy(ar_signal),
                "signal_type": self.get_signal_type(ar_signal),
                "signal_length": ar_signal.LENGTH
            }
            result["signals"].append(signal)

        ar_signal_puds = self.model.find_elements_of_type('I-SIGNAL-I-PDU')
        for ar_signal_pdu in ar_signal_puds:
            ar_signal_to_pdu_mappings = to_list(get_element_or_none(ar_signal_pdu, "I-SIGNAL-TO-PDU-MAPPINGS/I-SIGNAL-TO-I-PDU-MAPPING"))
            signal_to_pdu_mappings = []
            for ar_signal_to_pdu_mapping in ar_signal_to_pdu_mappings:
                signal_to_pdu_mapping = {
                    "name": ar_signal_to_pdu_mapping.SHORT_NAME,
                    "packing_byte_order": self.get_packing_byte_order(ar_signal_to_pdu_mapping),
                    "start_position": ar_signal_to_pdu_mapping.START_POSITION
                }
                signal_to_pdu_mappings.append(signal_to_pdu_mapping)

            signal_pdu = {
                "name": ar_signal_pdu.SHORT_NAME,
                "pdu_length": ar_signal_pdu.LENGTH,
                "unused_bit_pattern": ar_signal_pdu.UNUSED_BIT_PATTERN,
                "signal_to_pdu_mappings": signal_to_pdu_mappings
            }
            result["signal_to_pdus"].append(signal_pdu)

        return result
    

    def get_packing_byte_order(self, signal_to_pdu_mapping):
        if (signal_to_pdu_mapping.PACKING_BYTE_ORDER) == 'MOST-SIGNIFICANT-BYTE-LAST':
            return "1"

        if (signal_to_pdu_mapping.PACKING_BYTE_ORDER) == 'OPAQUE':
            return "2"

        return "0"
    

    def get_data_type_policy(self, signal):
        if (signal.DATA_TYPE_POLICY) == 'NETWORK-REPRESENTATION-FROM-COM-SPEC':
            return "1"

        if (signal.DATA_TYPE_POLICY) == 'TRANSFORMING-I-SIGNAL':
            return "2"

        return "0"
    

    def get_signal_type(self, signal):
        if (signal.I_SIGNAL_TYPE) == 'PRIMITIVE':
            return "1"

        return "0"


    def _get_ar_svc_deployments(self, ar_si_ref):
        someip_deployments = \
            self.model.find_elements_of_type('SOMEIP-SERVICE-INTERFACE-DEPLOYMENT',
                                             accept=lambda e: str(e.SERVICE_INTERFACE_REF) == ar_si_ref)
        dds_deployments = \
            self.model.find_elements_of_type('DDS-SERVICE-INTERFACE-DEPLOYMENT',
                                             accept=lambda e: str(e.SERVICE_INTERFACE_REF) == ar_si_ref)
        user_defined_deployments = \
            self.model.find_elements_of_type('USER-DEFINED-SERVICE-INTERFACE-DEPLOYMENT',
                                             accept=lambda e: str(e.SERVICE_INTERFACE_REF) == ar_si_ref)

        return someip_deployments + dds_deployments + user_defined_deployments

    def get_provided_svc_deployments(self, ar_port):
        """Extract provided service deployment information"""
        self._log.debug("Extracting the provided service deployment from interface at port {}"
                        .format(ar_port.get_fqn()))
        ar_deployments =self._get_ar_svc_deployments(ar_port.PROVIDED_INTERFACE_TREF)
        # Get the AUTOSAR Service Interface for AR Port
        ar_si = self._get_provided_ar_si_from_ar_port(ar_port.get_fqn())
        return [self.make_provided_deployment(ar_depl, ar_si) for ar_depl in ar_deployments]


    def get_required_svc_deployments(self, ar_port):
        """Extract provided service deployment information"""
        ar_deployments =self._get_ar_svc_deployments(ar_port.REQUIRED_INTERFACE_TREF)
        # Get the AUTOSAR Service Interface for AR Port
        ar_si = self._get_required_ar_si_from_ar_port(ar_port.get_fqn())
        return [self.make_required_deployment(ar_depl, ar_si) for ar_depl in ar_deployments]

    def _make_provided_someip_deployment(self, ar_deployment, ar_si):
        ports_config = []
        if ar_si is not None:
            self._log.debug("Constructing SOME/IP deployment for provided SERVICE-INSTANCE {}".format(ar_si.get_fqn()))
            if ar_si.short_tag() == "PROVIDED-SOMEIP-SERVICE-INSTANCE":
                ports_config = self.someip_svc_deployment.get_net_ports_config(
                    self._get_si_to_machine_mappings(ar_si.get_fqn()))
        si_deployment = self.someip_svc_deployment.get_provided_si_deployment(ar_si)
        deployment = self.someip_svc_deployment.get_instance_deployment(ar_deployment)
        psi_deployment = {**si_deployment, **deployment}

        service_deployment = SomeIpServiceDeployment()
        service_deployment.ports = ports_config
        service_deployment.deployment_id = psi_deployment["service_id"]
        service_deployment.instance_id = psi_deployment["instance_id"]
        service_deployment.sd_config = psi_deployment["sd_config"]
        service_deployment.major_version = psi_deployment["service_major_version"]
        service_deployment.minor_version = psi_deployment["service_minor_version"]
        service_deployment.provided = psi_deployment
        return service_deployment

    def _make_provided_dds_deployment(self, ar_deployment, ar_si):
        self._log.debug("Constructing DDS deployment for provided SERVICE-INSTANCE {}".format(ar_si.get_fqn()))
        deployment = self.dds_svc_deployment.get_instance_deployment(ar_deployment)
        si_deployment = self.dds_svc_deployment.get_provided_si_deployment(ar_si)
        psi_deployment = {**si_deployment, **deployment}

        service_deployment = DdsServiceDeployment()
        service_deployment.deployment_id = psi_deployment["service_id"]
        service_deployment.instance_id = psi_deployment["instance_id"]
        service_deployment.domain_id = psi_deployment["domain_id"]
        service_deployment.qos_profile = psi_deployment["qos_profile"]
        service_deployment.provided = psi_deployment
        return service_deployment

    def _make_provided_user_defined_deployment(self, ar_deployment, ar_si):
        # As someip is used for userdef network binding,
        # deployment instance information getter functions from someip deployment builder are used.
        ports_config = []
        if ar_si is not None:
            self._log.debug("Constructing user defined deployment for provided SERVICE-INSTANCE {}"
                            .format(ar_si.get_fqn()))
            if ar_si.short_tag() == "PROVIDED-USER-DEFINED-SERVICE-INSTANCE":
                ports_config = self.someip_svc_deployment.get_net_ports_config(
                    self._get_si_to_machine_mappings(ar_si.get_fqn()))
        si_deployment = self.someip_svc_deployment.get_provided_si_deployment(ar_si)

        deployment = self.user_defined_svc_deployment.get_instance_deployment(ar_deployment)
        psi_deployment = {**si_deployment, **deployment}

        service_deployment = UserDefinedServiceDeployment()
        service_deployment.ports = ports_config
        service_deployment.deployment_id = psi_deployment["service_id"]
        service_deployment.instance_id = psi_deployment["instance_id"]
        service_deployment.sd_config = psi_deployment["sd_config"]
        service_deployment.provided = psi_deployment
        return service_deployment

    def _make_required_someip_deployment(self, ar_deployment, ar_si):
        self._log.debug("Constructing SOME/IP deployment for required SERVICE-INSTANCE {}".format(ar_si.get_fqn()))
        ports_config = []
        if ar_si is not None:
            if ar_si.short_tag() == "REQUIRED-SOMEIP-SERVICE-INSTANCE":
                ports_config = self.someip_svc_deployment.get_net_ports_config(
                    self._get_si_to_machine_mappings(ar_si.get_fqn()))
        si_deployment = self.someip_svc_deployment.get_required_si_deployment(ar_si)
        deployment = self.someip_svc_deployment.get_instance_deployment(ar_deployment)
        rsi_deployment = {**si_deployment, **deployment}
        service_deployment = SomeIpServiceDeployment()
        service_deployment.ports = ports_config
        service_deployment.deployment_id = rsi_deployment["service_id"]
        service_deployment.instance_id = rsi_deployment["instance_id"]
        service_deployment.sd_config = rsi_deployment["sd_config"]
        service_deployment.major_version = rsi_deployment["service_major_version"]
        service_deployment.minor_version = rsi_deployment["service_minor_version"]
        service_deployment.required = rsi_deployment
        return service_deployment

    def _make_required_dds_deployment(self, ar_deployment, ar_si):
        self._log.debug("Constructing DDS deployment for required SERVICE-INSTANCE {}".format(ar_si.get_fqn()))
        deployment = self.dds_svc_deployment.get_instance_deployment(ar_deployment)
        si_deployment = self.dds_svc_deployment.get_required_si_deployment(ar_si)
        rsi_deployment = {**si_deployment, **deployment}

        service_deployment = DdsServiceDeployment()
        service_deployment.deployment_id = rsi_deployment["service_id"]
        service_deployment.instance_id = rsi_deployment["instance_id"]
        service_deployment.domain_id = rsi_deployment["domain_id"]
        service_deployment.qos_profile = rsi_deployment["qos_profile"]
        service_deployment.required = rsi_deployment
        return service_deployment

    def _make_required_user_defined_deployment(self, ar_deployment, ar_si):
        # As someip is used for userdef network binding,
        # deployment instance information getter functions from someip deployment builder are used.
        self._log.debug("Constructing user-defined deployment for required SERVICE-INSTANCE {}".format(ar_si.get_fqn()))
        ports_config = []
        if ar_si is not None:
            if ar_si.short_tag() == "REQUIRED-USER-DEFINED-SERVICE-INSTANCE":
                ports_config = self.someip_svc_deployment.get_net_ports_config(
                    self._get_si_to_machine_mappings(ar_si.get_fqn()))
        si_deployment = self.someip_svc_deployment.get_required_si_deployment(ar_si)

        deployment = self.user_defined_svc_deployment.get_instance_deployment(ar_deployment)
        rsi_deployment = {**si_deployment, **deployment}

        service_deployment = UserDefinedServiceDeployment()
        service_deployment.ports = ports_config
        service_deployment.deployment_id = rsi_deployment["service_id"]
        service_deployment.instance_id = rsi_deployment["instance_id"]
        service_deployment.sd_config = rsi_deployment["sd_config"]
        service_deployment.required = rsi_deployment
        return service_deployment

    def make_provided_deployment(self, ar_depl, ar_si):
        result = None
        if ar_depl.short_tag() == "SOMEIP-SERVICE-INTERFACE-DEPLOYMENT":
            result = self._make_provided_someip_deployment(ar_depl, ar_si)
        if ar_depl.short_tag() == "DDS-SERVICE-INTERFACE-DEPLOYMENT":
            result = self._make_provided_dds_deployment(ar_depl, ar_si)
        if ar_depl.short_tag() == "USER-DEFINED-SERVICE-INTERFACE-DEPLOYMENT":
            result = self._make_provided_user_defined_deployment(ar_depl, ar_si)
        assert result is not None, "Provided SERVICE-INTERFACE-DEPLOYMENT was not found for " + ar_si
        return result

    def make_required_deployment(self, ar_depl, ar_si):
        result = None
        if ar_depl.short_tag() == "SOMEIP-SERVICE-INTERFACE-DEPLOYMENT":
            result = self._make_required_someip_deployment(ar_depl, ar_si)
        if ar_depl.short_tag() == "DDS-SERVICE-INTERFACE-DEPLOYMENT":
            result = self._make_required_dds_deployment(ar_depl, ar_si)
        if ar_depl.short_tag() == "USER-DEFINED-SERVICE-INTERFACE-DEPLOYMENT":
            result = self._make_required_user_defined_deployment(ar_depl, ar_si)
        assert result is not None, "Required SERVICE-INTERFACE-DEPLOYMENT was not found for " + ar_si
        return result

    def populate_deployment(self, service, deployment):
        """Populate service with deployment information"""
        if type(deployment) is SomeIpServiceDeployment:
            self.someip_svc_deployment.populate_deployment(service, deployment)
        elif type(deployment) is UserDefinedServiceDeployment:
            # As someip is used for userdef network binding,
            # deployment population function from someip deployment builder is used.
            # When populate_deployment() function for userdef binding should differ from someip implementation,
            # will be better to call it from UserDefinedServiceDeploymentBuilder
            self.someip_svc_deployment.populate_deployment(service, deployment)
        elif type(deployment) is DdsServiceDeployment:
            self.dds_svc_deployment.populate_deployment(service, deployment)
