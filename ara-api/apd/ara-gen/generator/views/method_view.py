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
MethodView corresponding to a Method IM object.
"""

from generator.views.view import View

from generator.intermediate_model.communication_management.method import Method
from generator.views.error_domain_view import ApErrorView
from generator.views.error_domain_view import ErrorDomainView
from generator.views.argument_view import ArgumentView


class MethodView(View):
    """Specialized View of a method."""

    def __init__(self, method: Method) -> None:
        self._method = method
        self._input_argument_views = [self._make_argument_view(arg) for arg in method.input_arguments]
        self._output_argument_views = [self._make_argument_view(arg) for arg in method.output_arguments]
        super().__init__(method)

    def __str__(self):
        """To make debugging easier"""
        return self.name

    def __repr__(self):
        return self.__str__()

    @property
    def get_method(self):
        """Get the method in the view"""
        return self._method

    @property
    def get_args(self):
        """Get all the input and output args of the method"""
        return self._output_argument_views + self._input_argument_views

    @property
    def get_output_args(self):
        """Get the output arguments of the method"""
        return self._output_argument_views

    @property
    def get_input_args(self):
        """Get the input arguments of the method"""
        return self._input_argument_views

    @property
    def errors(self):
        error_views = []
        for error in self._method.errors:
            error_views += [ApErrorView(error)]
        # not sorted because we want preserve the order
        return error_views

    @property
    def error_domains(self):
        domains = set()
        for error in self._method.errors:
            domains.add(error.domain)
        domain_views = [ErrorDomainView(ed) for ed in domains]
        # sorted to ensure consistent appearance in generated files
        return sorted(domain_views)

    def _make_argument_view(self, arg):
        return ArgumentView(arg)

    @property
    def is_fire_and_forget(self):
        return self._method.is_fire_and_forget

