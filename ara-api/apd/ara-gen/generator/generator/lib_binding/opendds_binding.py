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

import os
import logging

from generator.parser.exception_handling import handle_method_exceptions
from generator.generator.datatype_container import DataTypeContainer
from generator.views.dds.model_to_view import ViewManipulations
from generator.views.service_view import ServiceView
from generator.views.component_view import ComponentView


class OpenDdsBinding:
    def __init__(self, renderer, output_dir, machine_dir) -> None:
        self._renderer = renderer
        self._output_dir = output_dir
        self._log = logging.getLogger(__name__)
        self.opendds_root_dir = os.path.join(self._output_dir, 'opendds')
        self.machine_config_root_dir = os.path.join(machine_dir, 'opendds')

    def write_guarded_file(self, template, ns, filename, **kwargs):
        output_dir = self.includes_dir_for(ns)
        self._renderer.write_output(
            template,
            output_dir,
            filename,
            header_base=self._renderer.include_guard(ns, filename),
            **kwargs
        )


    def load_template(self, template_name):
        return self._renderer.load_template(template_name)


    def generate_service_desc(self, service_interface):
        """Generate the cpp and h files for service description"""
        si_desc_template_h = self.load_template(
            "opendds_binding/service_desc_xxx_h.j2")
        si_desc_template_cpp = self.load_template(
            "opendds_binding/service_desc_xxx_cpp.j2")

        output_filename = "service_desc_{}.h".format(service_interface.standard_name)
        self._log.debug("Writing %s content to file", output_filename)
        self.write_guarded_file(
            si_desc_template_h,
            service_interface.namespaces,
            output_filename,
            service=service_interface)

        output_filename = "service_desc_{}.cpp".format(service_interface.standard_name)
        self._log.debug("Writing %s content to file", output_filename)
        self.write_guarded_file(
            si_desc_template_cpp,
            service_interface.namespaces,
            output_filename,
            service=service_interface)


    def generate_proxy(self, service: ServiceView):
        """Generate the proxy h file required by application"""
        proxy_template = self.load_template(
            "opendds_binding/proxy_xxx_h.j2")

        output_filename = "proxy_impl_{}.h".format(service.standard_name)

        self._log.debug("Writing content to file %s", output_filename)
        self.write_guarded_file(
            proxy_template,
            service.namespaces,
            output_filename,
            service=service)


    def generate_si_adapter(self, service: ServiceView):
        """Generate the adapter_<name>.h file for the service interface"""
        si_adapter_template = self.load_template(
            "opendds_binding/adapter_xxx_h.j2")

        output_filename = "adapter_{}.h".format(service.standard_name)
        self._log.debug("Writing content to file %s", output_filename)
        self.write_guarded_file(
            si_adapter_template,
            service.namespaces,
            output_filename,
            service=service)

    def generate_sm_definition(self, component: ComponentView, services_list: list):
        """
        Generate the opendds_service_mapping-<>.cpp
        for the service mapping
        """
        sm_def_template_cpp = self.load_template(
            "opendds_binding/opendds_service_mapping-xxx_cpp.j2")

        file_output_dir = self.opendds_root_dir
        self._renderer.write_output(
            sm_def_template_cpp, file_output_dir,
            "opendds_service_mapping-" + component.name + ".cpp",
            component=component, services_list=services_list)

    def generate_machine_config(self, machine, logging_settings):
        rtps_template = self.load_template("opendds_binding/xxx_rtps_ini.j2")
        output_filename = "{}_rtps.ini".format(machine.name)
        self._renderer.write_output(
            rtps_template,
            self.machine_config_root_dir,
            output_filename
        )

    def opendds_service_dir(self, service: ServiceView):
        return self.includes_dir_for(service.namespaces)

    def includes_dir_for(self, namespaces_list):
        if namespaces_list is None:
            self._log.debug("NS list is none")
            namespaces_list = []
        lowered_ns_list = [ x.lower() for x in namespaces_list]
        return os.path.join(self.opendds_root_dir, *lowered_ns_list)

    # @uptrace{SWS_CM_11101, 6dd7b521d8bcae43b12951716aeabf36af8f69c7}
    # @uptrace{SWS_CM_11102, bb5f8cd02558f219e59b29114459b448b3067a03}
    def _generate_type_idls(self, type_views):
        """Generate idl files for the whole types tree"""
        template_map = {
            'structure':             "opendds_binding/idl_types/struct_impl_type_idl.j2",
            'event_topic':           "opendds_binding/idl_types/event_topic_type_idl.j2",
            'method_request_topic':  "opendds_binding/idl_types/method_request_topic_type_idl.j2",
            'method_reply_topic':    "opendds_binding/idl_types/method_reply_topic_type_idl.j2",
            'union':                 "opendds_binding/idl_types/union_impl_type_idl.j2",
            'enum':                  "opendds_binding/idl_types/enum_impl_type_idl.j2",
            'map':                   "opendds_binding/idl_types/map_impl_type_idl.j2",
            'vector':                "opendds_binding/idl_types/vector_impl_type_idl.j2",
            'array':                 "opendds_binding/idl_types/array_impl_type_idl.j2",
            'aliased_impltype':      "opendds_binding/idl_types/aliased_impl_type_idl.j2",
            'aliased_basetype':      "opendds_binding/idl_types/aliased_base_type_idl.j2",
            'string':                "opendds_binding/idl_types/string_impl_type_idl.j2",
            'basetype':              "", # no need to generate anything for basetypes
        }

        for tv in type_views:
            kind = ViewManipulations.get_view_kind(tv)
            assert kind in template_map, "unknown view type {0}({1})".format(kind, tv)
            template_filename = template_map[kind]
            if template_filename:
                template = self.load_template(template_filename)
                typename = tv.type_name.lower()
                output_filename = "impl_type_{0}.idl".format(typename)

                self.write_guarded_file(template, tv.namespace, output_filename, type_view=tv)

    def _generate_event_topic_types_info(self, type_views):
        """Generate header files for the topic types"""
        template = self.load_template("opendds_binding/type_info_xxx_h.j2")
        for tv in type_views:
            typename = tv.type_name.lower()
            output_filename = "type_info_{0}.h".format(typename)
            self.write_guarded_file(template, tv.namespace, output_filename, dds_type=tv, ara_type=tv.data_type)

    def _generate_method_topic_types_info(self, type_views):
        template = self.load_template("opendds_binding/type_info_xxx_h.j2")
        for tv in type_views:
            typename = tv.type_name.lower()
            output_filename = "type_info_{0}.h".format(typename)
            self.write_guarded_file(template, tv.namespace, output_filename, dds_type=tv)

    def _generate_service_common_idls(self, services):
        template = self.load_template("opendds_binding/service_common_xxx_idl.j2")
        for service in services:
            self.write_guarded_file(template, service.namespaces, service.common_idl_name , service=service)

    @handle_method_exceptions(error_string_template="ara-idl type converters generation ERROR: {exception_text}")
    def generate_type_converters(self, services):
        """Generate ara-idl types converters"""
        struct_template = self.load_template("opendds_binding/type_converter_struct_xxx_h.j2")
        enum_template = self.load_template("opendds_binding/type_converter_enum_xxx_h.j2")

        conversions = []
        for service in services:
            conversions += service.get_interface_type_conversions()
            conversions += service.get_event_topic_type_conversions()
            conversions += service.get_field_notifier_topic_topic_conversions()
            conversions += service.get_method_dds_type_conversions()

        for conv in conversions:
            kind = ViewManipulations.get_view_kind(conv['dds_type'])
            if kind == 'structure':
                template = struct_template
            elif kind == 'enum':
                template = enum_template
            else:
                assert False, "unknown view type {0}({1})".format(kind, conv['dds_type'])

            output_filename = "type_converter_{0}.h".format(conv['dds_type'].type_name.lower())
            self.write_guarded_file(
                template,
                conv['dds_type'].namespace,
                output_filename,
                dds_type=conv['dds_type'],
                ara_type=conv['ara_type']
            )

    @handle_method_exceptions(error_string_template="idl type info headers generation ERROR: {exception_text}")
    def generate_type_info_headers(self, services):
        """Generate idl type info header files for the whole types tree"""
        event_types = []
        method_types = []
        for service in services:
            event_types += service.get_event_topic_types()
            event_types += service.get_field_notifier_topic_types()
            method_types += service.get_method_dds_types()['topic']
            method_types += service.get_field_method_dds_types()['topic']
        self._generate_event_topic_types_info(event_types)
        self._generate_method_topic_types_info(method_types)

    @handle_method_exceptions(error_string_template="idls generation ERROR: {exception_text}")
    def generate_idls(self, services):
        """Generate idl files for the whole types tree"""
        interface_types = DataTypeContainer(services).types
        event_types = []
        method_types = []
        for service in services:
            event_types += service.get_event_topic_types()
            event_types += service.get_field_notifier_topic_types()
            method_types += service.get_method_dds_types()['all']
            method_types += service.get_field_method_dds_types()['all']
        self._generate_service_common_idls(services)
        self._generate_type_idls(interface_types + event_types + method_types)
