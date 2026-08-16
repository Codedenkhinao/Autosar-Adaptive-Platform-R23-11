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
Generator
"""
import importlib
import logging
import os

from generator.generator.generator_settings import GeneratorSettings
from generator.generator.template_renderer import TemplateRenderer
from generator.generator.datatype_container import DataTypeContainer
from generator.views.service_view import ServiceView
from generator.views.someip.someip_service_view import SomeIpServiceView
from generator.views.user_defined.user_defined_service_view import UserDefinedServiceView
from generator.views.dds.dds_service_view import DdsServiceView
from generator.views.component_view import ComponentView
from generator.views.model_to_view import ViewManipulations

from generator.parser.exception_handling import handle_method_exceptions
from generator.generator.vehiclepackage_generator import VehiclePackage

class Generator:
    """
    Generator for intermediate model.
    """

    _LIB_BINDING_PACKAGE = 'generator.generator.lib_binding'
    _LIB_BINDING = {
        'someip' : {
            'vsomeip' : {
                'module' : _LIB_BINDING_PACKAGE + '.vsomeip_binding',
                'class' : 'VsomeipBinding',
            },
            'wrsomeip' : {
                'module' : _LIB_BINDING_PACKAGE + '.wrsomeip_binding',
                'class' : 'WRsomeipBinding',
            }
        },
        'user_defined' : {
            'vsomeip' : {
                'module' : _LIB_BINDING_PACKAGE + '.vsomeip_binding',
                'class' : 'VsomeipBinding',
            }
        },
        'dds' : {
            'opendds' : {
                'module' : _LIB_BINDING_PACKAGE + '.opendds_binding',
                'class' : 'OpenDdsBinding',
            }
        }
    }

    def __init__(self, args):
        self._settings = GeneratorSettings(args)
        self._log = logging.getLogger(__name__)
        self._renderer = TemplateRenderer(self._settings)
        self._skeleton_interface_header = None
        self._base_types = set()
        self._impl_types = set()

        self.generation_root = self._settings.output_dir
        self.includes_root_dir = os.path.join(self.generation_root, 'includes')
        self.machines_root_dir = os.path.join(self.generation_root, 'machines')
        self.swcl_root_dir = os.path.join(self.generation_root, 'software-clusters')
        self.swp_root_dir = os.path.join(self.generation_root, 'software-packages')
        self.processes_root_dir = os.path.join(self.generation_root, 'processes')
        self.net_bindings_root_dir = os.path.join(self.generation_root, 'net-bindings')
        self.e2e_root_dir = os.path.join(self.generation_root, 'e2e')

        self._someip_bindings = []
        for name in self._settings.someip_libs:
            module = importlib.import_module(Generator._LIB_BINDING['someip'][name]['module'])
            Binding = getattr(module, Generator._LIB_BINDING['someip'][name]['class'])
            binding = Binding(self._renderer, self.net_bindings_root_dir, self.machines_root_dir)
            self._someip_bindings.append(binding)

        self._userdef_bindings = []
        for name in self._settings.user_defined_libs:
            module = importlib.import_module(Generator._LIB_BINDING['user_defined'][name]['module'])
            Binding = getattr(module, Generator._LIB_BINDING['user_defined'][name]['class'])
            binding = Binding(self._renderer, self.net_bindings_root_dir, self.machines_root_dir)
            self._userdef_bindings.append(binding)

        self._dds_bindings = []
        for name in self._settings.dds_libs:
            module = importlib.import_module(Generator._LIB_BINDING['dds'][name]['module'])
            Binding = getattr(module, Generator._LIB_BINDING['dds'][name]['class'])
            binding = Binding(self._renderer, self.net_bindings_root_dir, self.machines_root_dir)
            self._dds_bindings.append(binding)


    def includes_dir_for(self, namespaces_list):
        lowered_ns_list = [ x.lower() for x in namespaces_list]
        return os.path.join(self.includes_root_dir, *lowered_ns_list)

    def _generate_interface(self, component):
        self.generate_type_headers(component)
        for service in component.services_list:
            self.generate_si_definition(service)
            if component.service_is_required(service):
                self.generate_proxy_h_cpp(service)
            if component.service_is_provided(service):
                self.generate_skeleton_h_cpp(service)

    def _split_services(self, services):
        someip_services = [service for service in services if type(service) is SomeIpServiceView]
        userdef_services = [service for service in services if type(service) is UserDefinedServiceView]
        dds_services = [service for service in services if type(service) is DdsServiceView]
        return {"someip": someip_services, "userdef": userdef_services, "dds": dds_services}


    def get_process_service_instances(self, process):
        mappings = process.get_si_mappings()
        provided_instances = [x["service"] for x in mappings["provided"]]
        required_instances = [x["service"] for x in mappings["required"]]
        all_instances = provided_instances + required_instances
        return {
            "provided": self._split_services(provided_instances),
            "required": self._split_services(required_instances),
            "all": self._split_services(all_instances),
        }


    def _generate_provided_service_bindings(self, bindings, services, s2s_mappings):
        for binding in bindings:
            for service in services:
                binding.generate_service_desc(service, s2s_mappings)
                binding.generate_si_adapter(service)


    def _generate_required_service_bindings(self, bindings, services, s2s_mappings):
        for binding in bindings:
            for service in services:
                binding.generate_service_desc(service, s2s_mappings)
                binding.generate_proxy(service)


    def _generate_network_binding(self, processes):
        # Provided and required service bindings can refer to the same service.
        # Some generated network binding files will be common.
        # These files contain information available only for the provided or the required service instance.
        # This information was the same but in schema v48 blacklisted service versions has been introduced
        # in the required service instance. The generation process is given. If a file already exists
        # the generator does not overwrite it. Required service bindings needs to be processed first.

        all_required_service_instances = []
        all_provided_service_instances = []
        s2s_mappings = ""

        for process in processes:
            service_instances = self.get_process_service_instances(process)
            all_required_service_instances.append(service_instances["required"])
            all_provided_service_instances.append(service_instances["provided"])
            s2s_mappings = process.get_s2s_mappings()

        for required_service_instances in all_required_service_instances:
            self._generate_required_service_bindings(self._someip_bindings, required_service_instances["someip"], s2s_mappings)
            self._generate_required_service_bindings(self._userdef_bindings, required_service_instances["userdef"], s2s_mappings)
            self._generate_required_service_bindings(self._dds_bindings, required_service_instances["dds"], s2s_mappings)

        for provided_service_instances in all_provided_service_instances:
            self._generate_provided_service_bindings(self._someip_bindings, provided_service_instances["someip"], s2s_mappings)
            self._generate_provided_service_bindings(self._userdef_bindings, provided_service_instances["userdef"], s2s_mappings)
            self._generate_provided_service_bindings(self._dds_bindings, provided_service_instances["dds"], s2s_mappings)


    @staticmethod
    def _unique_service_id(service_instances_list):
        seen = {}
        result = [seen.setdefault(x.service_id, x) for x in service_instances_list if x.service_id not in seen]
        return result


    def _generate_network_binding_sm(self, process, component):
        service_instances = self.get_process_service_instances(process)
        srv = self._unique_service_id(service_instances["all"]["someip"])
        if srv:
            for binding in self._someip_bindings:
                binding.generate_sm_definition(component, srv)
        srv = self._unique_service_id(service_instances["all"]["userdef"])
        if srv:
            for binding in self._userdef_bindings:
                binding.generate_sm_definition(component, srv)
        srv = self._unique_service_id(service_instances["all"]["dds"])
        if srv:
            for binding in self._dds_bindings:
                binding.generate_sm_definition(component, srv)


    def _generate_network_binding_config(self, machine, settings):
        provided_service_instances = self._split_services(machine.provided_services_list)
        required_service_instances = self._split_services(machine.required_services_list)
        all_service_instances = self._split_services(machine.services_list)
        if all_service_instances["someip"]:
            for binding in self._someip_bindings:
                binding.generate_machine_config(
                    machine,
                    provided_service_instances["someip"],
                    required_service_instances["someip"],
                    settings
                )
        if all_service_instances["userdef"]:
            for binding in self._userdef_bindings:
                binding.generate_machine_config(machine, provided_service_instances["userdef"], settings)
        if all_service_instances["dds"]:
            for binding in self._dds_bindings:
                binding.generate_machine_config(machine, settings)


    def _generate_library_interfaces(self, process):
        # no need for library-specific interfaces for someip and userdef yet
        service_instances = self.get_process_service_instances(process)
        for binding in self._dds_bindings:
            binding.generate_idls(service_instances["all"]["dds"])
            binding.generate_type_info_headers(service_instances["all"]["dds"])
            binding.generate_type_converters(service_instances["all"]["dds"])


    def _generate_swc(self, components):
        error_domains = set()
        for component in components:
            self._log.info('Generating proxies, skeletons and type headers for swc "%s"', component.name)
            self._generate_interface(component)

            error_domains.update(component.error_domains)

        self._generate_error_domain_headers(error_domains)


    def _generate_com_manifests(self, process):
        output_filename = "{}_CM_MANIFEST.json".format(process.name)
        com_template = self._renderer.load_template("com_manifest.j2")
        self._renderer.write_output(com_template, self.processes_root_dir, output_filename, process=process)

    def _generate_em_manifests(self, process):
        output_filename = "{}_EM_MANIFEST.json".format(process.name)
        em_template = self._renderer.load_template("execution_manifest_json.j2")
        self._renderer.write_output(em_template, self.processes_root_dir, output_filename, process=process)

    def _generate_lt_manifests(self, process):
        output_filename = "{}_LT_MANIFEST.json".format(process.name)
        lt_template = self._renderer.load_template("lt_manifest_json.j2")
        self._renderer.write_output(lt_template, self.processes_root_dir, output_filename, process=process)

    def _generate_s2s_manifests(self, process):
        output_filename = "{}_S2S_MANIFEST.json".format(process.name)
        s2s_template = self._renderer.load_template("s2s_manifest_json.j2")
        self._renderer.write_output(s2s_template, self.processes_root_dir, output_filename, process=process)

    def _generate_per_manifests(self, process):
        output_filename = "{}_PER_MANIFEST.json".format(process.name)
        per_template = self._renderer.load_template("persistency_manifest.j2")
        self._renderer.write_output(per_template, self.processes_root_dir, output_filename, process=process)

    def _generate_sw_cluster_manifest(self, swcl):
        output_filename = "{}_SWCL_MANIFEST.json".format(swcl.name)
        swcl_template = self._renderer.load_template("swcl_manifest_json.j2")
        self._renderer.write_output(swcl_template, self.swcl_root_dir, output_filename, swcl=swcl)

    def _generate_sw_clusters(self, swcls):
        for swcl in swcls:
            self._log.info('Generating swcl for "%s"', swcl.name)
            self._generate_sw_cluster_manifest(swcl)

    def _generate_sw_package_manifest(self, swp):
        output_filename = "{}_SWP_MANIFEST.json".format(swp.name)
        swp_template = self._renderer.load_template("swpkg_manifest_json.j2")
        self._renderer.write_output(swp_template, self.swp_root_dir, output_filename, swp=swp)

    def _generate_sw_packages(self, swps):
        for swp in swps:
            self._log.info('Generating swp for "%s"', swp.name)
            self._generate_sw_package_manifest(swp)

    def _generate_si_manifest(self, process):
        output_filename = "{}_SI_MANIFEST.json".format(process.name)
        template = self._renderer.load_template("service_instance_manifest_json.j2")
        mappings = process.get_si_mappings()
        self._renderer.write_output(template, os.path.join(self._settings.output_dir, 'processes'),
                          output_filename, mappings=mappings)

    def _generate_supervised_entity(self, supervised_entity):
        output_filename = "{}.h".format(supervised_entity.name)
        template = self._renderer.load_template("supervised_entity_h.j2")
        self.write_standard_header(template, supervised_entity.namespace, output_filename, supervised_entity=supervised_entity)

    def _generate_supervised_entities(self, component: ComponentView):
        for supervised_entity in component.supervised_entity_interfaces:
            self._log.info('Generating supervised entity "%s"', supervised_entity.name)
            self._generate_supervised_entity(supervised_entity)

    def _generate_health_channel(self, health_channel):
        output_filename = "{}.h".format(health_channel.name)
        template = self._renderer.load_template("health_channel_h.j2")
        self.write_standard_header(template, health_channel.namespace, output_filename, health_channel=health_channel)

    def _generate_health_channels(self, component: ComponentView):
        for health_channel in component.health_channel_interfaces:
            self._log.info('Generating health channel "%s"', health_channel.name)
            self._generate_health_channel(health_channel)

    def _generate_recovery_notification(self, recovery_notification):
        output_filename = "{}.h".format(recovery_notification.name)
        template = self._renderer.load_template("recovery_notification_h.j2")
        self.write_standard_header(template, recovery_notification.namespace, output_filename, recovery_notification=recovery_notification)

    def _generate_recovery_notifications(self, component: ComponentView):
        for recovery_notification in component.recovery_notification_interfaces:
            self._log.info('Generating health channel "%s"', recovery_notification.name)
            self._generate_recovery_notification(recovery_notification)

    def _generate_tsync_manifest(self, machine):
        output_filename = "{}_TS_MANIFEST.json".format(machine.name)
        template = self._renderer.load_template("tsync_config_json.j2")
        self._renderer.write_output(template, self.machines_root_dir, output_filename, tsync_config=machine.tsync_config)
        

    def _generate_phm_manifest(self, machine):
        output_filename = "{}_PHM_MANIFEST.json".format(machine.name)
        template = self._renderer.load_template("phm_config_json.j2")
        self._renderer.write_output(template, self.machines_root_dir, output_filename, phm_config=machine.phm_config)

    def _generate_processes(self, processes):
        if 'ALL' in self._settings.generate or 'CONFIG' in self._settings.generate:
            functional_clusters = self._settings.functional_clusters
            self._log.info("Generating for functional cluster: %s", functional_clusters)
            for process in processes:
                self._log.info('Generating manifests for process "%s"', process.name)
                if 'ALL' in functional_clusters or 'CM' in functional_clusters:
                    self._log.info("Generating CM")
                    self._generate_com_manifests(process)
                if 'ALL' in functional_clusters or 'EM' in functional_clusters:
                    self._log.info("Generating EM")
                    self._generate_em_manifests(process)
                if 'ALL' in functional_clusters or 'PER' in functional_clusters:
                    self._log.info("Generating PER")
                    self._generate_per_manifests(process)
                if 'ALL' in functional_clusters or 'SI' in functional_clusters:
                    self._log.info("Generating SI")
                    self._generate_si_manifest(process)
                if 'ALL' in functional_clusters or 'LT' in functional_clusters:
                    self._log.info("Generating LT")
                    self._generate_lt_manifests(process)
                if 'ALL' in functional_clusters or 'S2S' in functional_clusters:
                    self._log.info("Generating S2S")
                    self._generate_s2s_manifests(process)
                if process.e2e_event_protection_props:
                    self._generate_e2e_event_protection_props(process.e2e_event_protection_props)
        if 'ALL' in self._settings.generate or 'CODE' in self._settings.generate:
            self._generate_network_binding(processes)
            for process in processes:
                self._log.info('Generating code for process "%s"', process.name)
                self._generate_library_interfaces(process)
                error_domains = set()
                for component in process.component_views:
                    self._log.info('--Generating network bindings for swc "%s"', component.name)
                    self._generate_network_binding_sm(process, component)

                    error_domains.update(component.error_domains)
                # we collect error_domains in above loop and apply them below
                for component in process.component_views:
                    self.generate_sm_definition(component, sorted(error_domains))

                for component in process.component_views:
                    self._generate_supervised_entities(component)
                    self._generate_health_channels(component)
                    self._generate_recovery_notifications(component)

                if 'RECURSIVE' in self._settings.generate:
                    self._generate_swc(process.component_views)
                    self._log.info('--Recursively generating interface for %s', process.component_views)


    def _generate_machine_manifest(self, machine):
        output_filename = "{}_machine_manifest.json".format(machine.name)
        em_template = self._renderer.load_template("machine_manifest_json.j2")
        self._renderer.write_output(em_template, self.machines_root_dir, output_filename, configuration=machine.configuration)

    def _generate_dlt_config(self, machine):
        output_filename = "{}_dlt.conf".format(machine.name)
        log_config_template = self._renderer.load_template("dlt_conf.j2")
        self._renderer.write_output(log_config_template, self.machines_root_dir, output_filename, machine_name=machine.name)

    def _generate_network_config(self, machine):
        output_filename = "{}_etc_network_interfaces".format(machine.name)
        template = self._renderer.load_template("etc_network_interfaces.j2")
        self._renderer.write_output(template, self.machines_root_dir, output_filename, host=machine)

    def _generate_machines(self, machines):
        for machine in machines:
            self._log.info('Generating Configuration for machine "%s"', machine.name)
            self._generate_network_binding_config(machine, self._settings.logging_settings)
            self._generate_machine_manifest(machine)
            self._generate_network_config(machine)
            self._generate_dlt_config(machine)
            functional_clusters = self._settings.functional_clusters
            if 'ALL' not in functional_clusters and 'PHM' not in functional_clusters:
                continue
            if machine.phm_config.get("supervision_checkpoints") or machine.phm_config.get("global_supervisions") or machine.phm_config.get("health_channels_external"):
                self._generate_phm_manifest(machine)
            if 'ALL' not in functional_clusters and 'TS' not in functional_clusters:
                continue    
            self._generate_tsync_manifest(machine)

    def _generate_vpkg_package(self, vpkg):
        self._log.info("Generating vehicle package")
        vehicle_package = VehiclePackage(vpkg["input_arxml"], vpkg["certificate_files"], vpkg["private_key"], vpkg["output"])
        vehicle_package.calculate_swpkg_size()
        vehicle_package.pack()

    def generate(self, model):
        """
        Generates proxy/skeleton files from the intermediate model,
        the generator expects the model to be a list of MachineViews.
        """
        self._log_invocation_details()

        self._log.debug('generation started for intermediate model "%s"', model)

        if model["components"]:
            self._generate_swc(model["components"])

        if model["processes"]:
            self._generate_processes(model["processes"])

        if model["machines"] and self._settings.processes is None:
            self._generate_machines(model["machines"])

        if model["types"]:
            self._generate_types(model["types"])
            
        if model["swcl"]:
            self._generate_sw_clusters(model["swcl"])

        if model["swp"]:
            self._generate_sw_packages(model["swp"])
        
        if model["vpkg"]:
            self._generate_vpkg_package(model["vpkg"])

    def _generate_error_domain_headers(self, error_domains):
        if error_domains:
            error_domain_template = self._renderer.load_template("error_domain_xxx_h.j2")
            for error_domain in error_domains:
                output_filename = "error_domain_{0}.h".format(error_domain.standard_name)
                self.write_standard_header(error_domain_template, [], output_filename, error_domain=error_domain)


    def write_standard_header(self, template, namespaces, filename, **kwargs):
        output_dir = self.includes_dir_for(namespaces)
        self._renderer.write_output(
            template,
            output_dir,
            filename,
            header_base=self._renderer.include_guard(namespaces, filename),
            **kwargs
        )


    def _generate_types(self, type_views):
        template_map = {
            'structure':         "struct_impl_type_h.j2",
            'enum':              "enum_impl_type_h.j2",
            'map':               "map_impl_type_h.j2",
            'vector':            "vector_impl_type_h.j2",
            'array':             "array_impl_type_h.j2",
            'aliased_impltype':  "aliased_impl_type_h.j2",
            'aliased_basetype':  "aliased_base_type_h.j2",
            'string':            "string_impl_type_h.j2",
            'basetype':          "base_type_h.j2",
        }

        for tv in list(type_views):
            kind = ViewManipulations.get_view_kind(tv)
            assert kind in template_map, "unknown view type {0}({1})".format(kind, tv)
            template = self._renderer.load_template(template_map[kind])
            typename = tv.type_name.lower()
            if kind == "basetype":
                output_filename = "base_type_{0}.h".format(typename)
            else:
                output_filename = "impl_type_{0}.h".format(typename)
            self.write_standard_header(template, tv.namespace, output_filename, type_view=tv)
            

    @handle_method_exceptions(error_string_template="type headers generation ERROR: {exception_text}")
    def generate_type_headers(self, component):
        """Generate header files for the whole types tree"""

        type_views = DataTypeContainer(component.services_list + component.kvs_interfaces).types
        self._generate_types(type_views)


    def generate_si_definition(self, service_interface: ServiceView):
        """
        Generate the <name>.h file for the service interface
        """
        si_def_template_h = self._renderer.load_template(
            "xxx_common_h.j2")

        output_filename = service_interface.standard_name + "_common.h"
        self.write_standard_header(si_def_template_h, service_interface.namespaces,
                          output_filename,
                          service=service_interface)


    def generate_proxy_h_cpp(self, service: ServiceView):
        """Generate the proxy h file required by application"""
        proxy_template = self._renderer.load_template("xxx_proxy_h.j2")

        output_filename = service.standard_name + "_proxy.h"

        self._log.debug("Writing content to file %s", output_filename)
        self.write_standard_header(proxy_template, service.namespaces,
                          output_filename,
                          service=service)


    def generate_skeleton_h_cpp(self, service: ServiceView, machine=None):
        """Generate the skeleton h file required by application"""
        skeleton_template = self._renderer.load_template("xxx_skeleton_h.j2")

        output_filename = service.standard_name + "_skeleton.h"

        self._log.debug("Writing content of %s to file", output_filename)
        self.write_standard_header(skeleton_template, service.namespaces,
                          output_filename,
                          machine=machine,
                          service=service)

    def generate_sm_definition(self, component: ComponentView, error_domains):
        """
        Generate the ara_com_main-<name>.cpp for the service mapping
        """
        cm_def_template_cpp = self._renderer.load_template("ara_com_main_definition_cpp.j2")

        file_output_dir = os.path.join(self.net_bindings_root_dir)

        self._renderer.write_output(cm_def_template_cpp, file_output_dir,
                          "ara_com_main-{}.cpp".format(component.standard_name),
                          component=component,
                          error_domains=error_domains)


    def _log_invocation_details(self):
        config_message = "ARAGen Standard Generator started with:\n\t"
        config_message += "\n\t".join(self._settings.configuration_dump)
        config_message = config_message.rstrip()

        self._log.debug(config_message)

    def _generate_e2e_event_protection_props(self, e2e_event_protection_props):
        """Generate the json files for e2e event protection props description"""
        e2e_dataid_mapping = self._renderer.load_template("e2e_dataid_mapping_json.j2")
        e2e_statemachines = self._renderer.load_template("e2e_statemachines_json.j2")

        file_output_dir = os.path.join(self.e2e_root_dir)

        self._renderer.write_output(e2e_dataid_mapping, file_output_dir, "e2e_dataid_mapping.json",
                                    End2EndEventProtectionProps=e2e_event_protection_props)
        self._renderer.write_output(e2e_statemachines, file_output_dir, "e2e_statemachines.json",
                                    End2EndEventProtectionProps=e2e_event_protection_props)

