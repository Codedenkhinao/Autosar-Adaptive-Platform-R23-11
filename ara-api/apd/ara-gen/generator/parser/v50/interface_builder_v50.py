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

from generator.parser.v49.interface_builder_v49 import InterfaceBuilder_v49
from .cpp_impltypes_v50 import CppTypesParser_v50
from generator.intermediate_model.communication_management.trigger import Trigger
from generator.parser.tree_helper import get_element_or_none

class InterfaceBuilder_v50(InterfaceBuilder_v49):

    def __init__(self, model, args):
        super().__init__(model, args)
        self._cpptype_parser = CppTypesParser_v50(model, self._apptype_parser)


    def get_triggers(self, ar_interface):
        """Get the triggers contained in an interface"""
        self._log.debug("Getting the trigger contained in SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))
        if_triggers = getattr(ar_interface, "TRIGGERS", None)
        if if_triggers is None:
            self._log.trace("No triggers contained in SERVICE-INTERFACE {}".format(ar_interface.SHORT_NAME))
            return []
        ar_triggers = if_triggers.find_elements_of_type("TRIGGER")
        triggers = [Trigger(ar_trigger.SHORT_NAME) for ar_trigger in ar_triggers]
        return triggers

    def populate_interface(self, ar_interface, service):
        self._log.debug("Populating SERVICE-INTERFACE {}".format(ar_interface.get_fqn()))
        service.namespaces = self._get_service_namespaces(ar_interface)
        for event in self.get_events(ar_interface):
            service.add_event(event)
        for field in self.get_fields(ar_interface):
            service.add_field(field)
        for method in self.get_methods(ar_interface, service):
            service.add_method(method)
        for trigger in self.get_triggers(ar_interface):
            service.add_trigger(trigger)
        service.major_version = get_element_or_none(ar_interface, "MAJOR-VERSION")
        service.minor_version = get_element_or_none(ar_interface, "MINOR-VERSION")
