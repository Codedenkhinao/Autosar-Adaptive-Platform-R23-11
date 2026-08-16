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

# pylint: disable=too-many-lines,too-many-public-methods
import logging
from generator.intermediate_model.communication_management.event import Event
from generator.intermediate_model.communication_management.method import Method
from generator.intermediate_model.communication_management.method import \
    Argument
# pylint: disable=line-too-long
from generator.intermediate_model.communication_management.error_domain import ApError, ApErrorDomain
from generator.intermediate_model.communication_management.field import Field
# pylint: enable=line-too-long
from generator.views.error_domain_view import ErrorDomainView
from generator.parser.tree_helper import get_element_or_die, get_element_or_none

from .app_types import AppTypesParser
from .old_impltypes import ImplTypesParser
from .cpp_impltypes import CppTypesParser


def _is_true(text):
    """Check if text equals true, case insensitive"""
    return text is not None and str(text).strip().lower() == 'true'

class InterfaceBuilder:

    def __init__(self, model, package_path_fallback):
        self._log = logging.getLogger(__name__)
        self.model = model
        self._package_path_fallback = package_path_fallback
        self._apptype_parser = AppTypesParser(model)
        self._impltype_parser = ImplTypesParser(model, package_path_fallback)
        self._cpptype_parser = CppTypesParser(model, self._apptype_parser)
        self._error_domains = self.get_error_domains()
        self._error_domain_views = self._error_domains_to_views(self._error_domains)

    def _error_domains_to_views(self, error_domains):
        # just put to views, no meaningful processing
        # needed for uniformity with current architecture
        return [ErrorDomainView(ed) for ed in error_domains]


    def _get_service_namespaces(self, ar_interface):
        """Extract the service namespaces from a service-interface ar-object"""
        self._log.debug("Extracting the namespace of the Service from the SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))

        if hasattr(ar_interface, 'NAMESPACES'):
            namespaces = ar_interface.NAMESPACES
            if namespaces is not None:
                return CppTypesParser.parse_namespaces(namespaces)
        else:
            if self._package_path_fallback:
                self._log.warning("No namespaces were found in the following interface {}! Fallback to Packages "
                                  "hierarchy".format(ar_interface.SHORT_NAME))
                return ar_interface.get_parent_package_hierarchy_as_list()
            else:
                self._log.warning("No namespaces were found in the following interface {}!"
                                  .format(ar_interface.SHORT_NAME))
                return []


    def resolve_type_ref(self, ar_ref, ar_interface):
        self._log.debug("Resolving Type reference {} from interface {}".format(ar_ref.text, ar_interface.get_fqn()))
        type_kind = ar_ref.get('DEST')

        if type_kind.startswith('APPLICATION'):
            app_type_ref = ar_ref
            ar_ref = self._apptype_parser.get_cpp_from_app_type(app_type_ref, ar_interface)
            assert ar_ref is not None, \
                "Could not resolve {0} {1}. The mapping to {2} is broken.".format(
                type_kind, app_type_ref, "STD-CPP-IMPLEMENTATION-DATA-TYPE")
            type_kind = ar_ref.get('DEST')

        if type_kind == 'STD-CPP-IMPLEMENTATION-DATA-TYPE':
            result = self._cpptype_parser.get_cpp_type(ar_ref)
        elif type_kind == "IMPLEMENTATION-DATA-TYPE":
            result = self._impltype_parser.get_impl_type(ar_ref)
        else:
            assert False, "Wrong reference"

        return result


    def get_type(self, ar_entity, ar_interface):
        ar_type_refs = ar_entity.find_elements_of_type("TYPE-TREF")
        assert len(ar_type_refs) == 1, "Exactly one TYPE-TREF expected for {0}, found {1}".format(
            ar_entity.get_fqn(), len(ar_type_refs))

        return self.resolve_type_ref(ar_type_refs[0], ar_interface)


    def get_method_arguments(self, ar_method, method, service, ar_interface):
        """Get the method arguments"""
        arguments = getattr(ar_method, "ARGUMENTS", None)
        if arguments is None:
            return
        ar_args = ar_method.find_elements_of_type("ARGUMENT-DATA-PROTOTYPE")
        output = []
        for ar_arg in ar_args:
            arg_impl_type = self.get_type(ar_arg, ar_interface)
            arg_direction = ar_arg.DIRECTION.lower()
            argument = Argument(ar_arg.SHORT_NAME, arg_impl_type)
            method.add_argument(argument, arg_direction)


    def find_error(self, error_fqn):
        for error_domain in self._error_domains:
            for error in error_domain.errors:
                if error.fqn == error_fqn:
                    return error
        return None


    def get_method_errors(self, ar_method, method):
        self._log.debug("Getting the possible error codes for Method {}".format(ar_method.SHORT_NAME))
        ar_error_refs = get_element_or_none(ar_method, "POSSIBLE-AP-ERROR-REFS/POSSIBLE-AP-ERROR-REF")
        if ar_error_refs is not None:
            for ar_error_ref in ar_error_refs:
                self._log.debug("Found error code {} for Method {}".format(ar_error_ref.text, ar_method.SHORT_NAME))
                ar_error = self.model.find_referable(ar_error_ref.text)
                error = self.find_error(ar_error.get_fqn())
                method.add_error(error)


    def get_events(self, ar_interface):
        """Get the events contained in an interface"""
        self._log.debug("Getting the events contained in SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))
        if_events = getattr(ar_interface, "EVENTS", None)
        if if_events is None:
            self._log.trace("No events contained in SERVICE-INTERFACE {}".format(ar_interface.SHORT_NAME))
            return []
        ar_events = if_events.find_elements_of_type("VARIABLE-DATA-PROTOTYPE")
        events = [Event(ar_event.SHORT_NAME) for ar_event in ar_events]
        for ar_event, event in zip(ar_events, events):
            self._log.debug("Parsing types contained in Event {} in SERVICE-INTERFACE {}"
                            .format(ar_event.SHORT_NAME, ar_interface.SHORT_NAME))
            event.impl_type = self.get_type(ar_event, ar_interface)
        return events


    def get_fields(self, ar_interface):
        """Get the fields of a service interface"""
        self._log.debug("Getting the fields contained in SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))
        if_fields = getattr(ar_interface, "FIELDS", None)
        if if_fields is None:
            self._log.trace("No field contained in SERVICE-INTERFACE {}".format(ar_interface.SHORT_NAME))
            return []
        ar_fields = if_fields.find_elements_of_type("FIELD")
        fields = [Field(ar_field.SHORT_NAME) for ar_field in ar_fields]
        for ar_field, field in zip(ar_fields, fields):
            self._log.debug("Parsing types, notifiers, getters and setters from Field {} in SERVICE-INTERFACE {}"
                            .format(ar_field.SHORT_NAME, ar_interface.SHORT_NAME))
            field.impl_type = self.get_type(ar_field, ar_interface)
            field.has_notifier = _is_true(ar_field.HAS_NOTIFIER)
            field.has_getter = _is_true(ar_field.HAS_GETTER)
            field.has_setter = _is_true(ar_field.HAS_SETTER)
        return fields

    def get_methods(self, ar_interface, service):
        """Get the methods of a service interface"""
        self._log.debug("Getting the methods contained in SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))
        if_methods = getattr(ar_interface, "METHODS", None)
        if if_methods is None:
            self._log.trace("No methods contained in SERVICE-INTERFACE {}".format(ar_interface.SHORT_NAME))
            return []
        ar_methods = if_methods.find_elements_of_type("CLIENT-SERVER-OPERATION")
        methods = [Method(ar_method.SHORT_NAME) for ar_method in ar_methods]
        for ar_method, method in zip(ar_methods, methods):
            self._log.debug("Parsing arguments and errors from Method {} in SERVICE-INTERFACE {}"
                            .format(ar_method.SHORT_NAME, ar_interface.SHORT_NAME))
            self.get_method_arguments(ar_method, method, service, ar_interface)
            self.get_method_errors(ar_method, method)
            method.is_fire_and_forget = _is_true(get_element_or_none(ar_method, "FIRE-AND-FORGET"))
        return methods


    def get_error_domains(self):
        domains = {}
        self._log.trace("Parsing all AP-APPLICATION-ERROR-DOMAINs.")
        ar_error_domains = self.model.find_elements_of_type("AP-APPLICATION-ERROR-DOMAIN")
        for ar_error_domain in ar_error_domains:
            self._log.debug("Parsing AP-APPLICATION-ERROR-DOMAIN {}".format(ar_error_domain.get_fqn()))
            namespaces = self._cpptype_parser.get_namespaces(ar_error_domain)
            value = ar_error_domain.VALUE
            fqn = ar_error_domain.get_fqn()
            error_domain = ApErrorDomain(fqn, namespaces, value)
            domains[fqn] = error_domain

        self._log.trace("Parsing all AP-APPLICATION-ERRORs.")
        ar_errors = self.model.find_elements_of_type("AP-APPLICATION-ERROR")
        for ar_error in ar_errors:
            self._log.debug("Parsing AP-APPLICATION-ERROR {}".format(ar_error.get_fqn()))
            domain_ref = ar_error.ERROR_DOMAIN_REF
            fqn = ar_error.get_fqn()
            error_code = ar_error.ERROR_CODE
            desc = get_element_or_none(ar_error, "DESC/L-2")
            error = ApError(fqn, desc, error_code)
            corresponding_domain = domains[domain_ref]
            self._log.debug("Adding AP-APPLICATION-ERROR {} to Domain {}"
                            .format(ar_error.SHORT_NAME, corresponding_domain))
            corresponding_domain.add_error(error)

        return list(domains.values())

    def get_error_domain_views(self):
        self._log.info("Getting all ErrorDomain Views.")
        return self._error_domain_views

    def populate_interface(self, ar_interface, service):
        self._log.debug("Populating SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))
        service.namespaces = self._get_service_namespaces(ar_interface)
        for event in self.get_events(ar_interface):
            service.add_event(event)
        for field in self.get_fields(ar_interface):
            service.add_field(field)
        for method in self.get_methods(ar_interface, service):
            service.add_method(method)
        service.major_version = get_element_or_none(ar_interface, "MAJOR-VERSION")
        service.minor_version = get_element_or_none(ar_interface, "MINOR-VERSION")
