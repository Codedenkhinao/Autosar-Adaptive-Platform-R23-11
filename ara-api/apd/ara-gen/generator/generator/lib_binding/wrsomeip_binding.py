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
WrSomeip class for generator
"""

import os
import logging
from generator.views.service_view import ServiceView
from generator.views.component_view import ComponentView
from generator.parser.exception_handling import handle_method_exceptions


class WRsomeipBinding():
    """ class constructor """
    def __init__(self, renderer, output_dir, machine_dir) -> None:
        self._renderer = renderer
        self._output_dir = output_dir
        self._log = logging.getLogger(__name__)
        self.wrsomeip_root_dir = os.path.join(output_dir, 'wrsomeip')
        self.machine_config_root_dir = os.path.join(machine_dir, 'wrsomeip')

    def wrsomeip_service_dir(self, service: ServiceView):
        if service.namespaces is not None:
            return os.path.join(self.wrsomeip_root_dir, *service.namespaces)

        return self.wrsomeip_root_dir

    def write_guarded_file(self, template, service_view, filename, **kwargs):
        output_dir = self.wrsomeip_service_dir(service_view)
        self._renderer.write_output(
            template,
            output_dir,
            filename,
            header_base=self._renderer.include_guard(service_view.namespaces, filename),
            **kwargs
        )

    def load_template(self, template_name):
        return self._renderer.load_template(template_name)

    @handle_method_exceptions(error_string_template="WRSOMEIP serv desc ERROR: {exception_text}")
    def generate_service_desc(self, service_interface):
        """Generate the cpp and h files for service description"""
        si_desc_template_h = self.load_template("wrsomeip_binding/service_desc_xxx_h.j2")
        si_desc_template_cpp = self.load_template("wrsomeip_binding/service_desc_xxx_cpp.j2")

        output_filename = f"service_desc_{service_interface.standard_name}.h"
        self._log.debug("Writing %s content to file", output_filename)
        self.write_guarded_file(si_desc_template_h, service_interface, output_filename, service=service_interface)

        output_filename = f"service_desc_{service_interface.standard_name}.cpp"
        self._log.debug("Writing %s content to file", output_filename)
        self.write_guarded_file(si_desc_template_cpp, service_interface, output_filename, service=service_interface)

    @handle_method_exceptions(error_string_template="WRSOMEIP JSON config ERROR: {exception_text}")
    def generate_wrsomeip_json(self, machine, provided_services, required_services, logging_settings):
        """Generate the wrsomeip json file required by Wind River someip"""
        wrsomeip_template = self.load_template("wrsomeip_binding/xxx_wrsomeip_json.j2")

        output_filename = f"{machine.name}_wrsomeip.json"
        self._renderer.write_output(
            wrsomeip_template,
            self.machine_config_root_dir,
            output_filename,
            applications=machine.process_views,
            machine=machine,
            services=provided_services,
            required_services=required_services,
            log_settings=logging_settings
        )

    def generate_proxy(self, service: ServiceView):
        """Generate the proxy h file required by application"""
        proxy_wrsomeip_template = self.load_template("wrsomeip_binding/proxy_wrsomeip_xxx_h.j2")

        output_filename = f"proxy_impl_{service.standard_name}.h"
        self._log.debug("Writing content to file %s", output_filename)
        self.write_guarded_file(proxy_wrsomeip_template, service, output_filename, service=service)

    def generate_si_adapter(self, service: ServiceView):
        """Generate the adapter_<name>.h file for the service interface"""
        si_adapter_template = self.load_template("wrsomeip_binding/adapter_xxx_h.j2")
        output_filename = f"adapter_{service.standard_name}.h"
        self._log.debug("Writing content to file %s", output_filename)
        self.write_guarded_file(si_adapter_template, service, output_filename, service=service)

    def generate_sm_definition(self, component: ComponentView, services_list: list):
        """
        Generate the wrsomeip_service_mapping-<>.cpp
        for the service mapping
        """
        sm_def_template_cpp = self.load_template("wrsomeip_binding/wrsomeip_service_mapping-xxx_cpp.j2")

        self._renderer.write_output(
            sm_def_template_cpp,
            self.wrsomeip_root_dir,
            f"wrsomeip_service_mapping-{component.standard_name}.cpp",
            component=component,
            services_list=services_list
        )

    def generate_machine_config(self, machine, provided_services, required_services, logging_settings):
        self.generate_wrsomeip_json(machine, provided_services, required_services, logging_settings)
