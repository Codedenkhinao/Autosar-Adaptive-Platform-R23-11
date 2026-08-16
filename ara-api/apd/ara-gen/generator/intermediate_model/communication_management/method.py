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
Method class.
"""
from typing import List
from .error_domain import ApError

from ..types.impl_type import ImplDataType


class Argument(object):
    """Describes an Argument within a method"""

    def __init__(self, name: str, impl_type: ImplDataType) -> None:
        self._name = name
        self._impl_type = impl_type

    def __str__(self):
        """To make debugging easier"""
        return "Argument {} for Method {}".format(self._name, self._method_fqn)

    def __repr__(self):
        return self.__str__()

    @property
    def name(self):
        """Get the name of the Argument."""
        return self._name

    @property
    def impl_type(self):
        """Get the implmentation type of the Argument."""
        return self._impl_type


class Method(object):
    """Describes a Method within a service"""
    def __init__(self, name: str) -> None:
        if name == "":
            raise AttributeError("A Method must have a name")
        self._name = name
        self._input_arguments = []  # type: List[Argument]
        self._output_arguments = []  # type: List[Argument]
        self._errors = []  # type: List[ApError]
        self._deployment = None
        self.is_fire_and_forget = None

    def __str__(self):
        """To make debugging easier"""
        return "Method: " + self.name

    def __repr__(self):
        return self.__str__()

    @property
    def name(self):
        """Get the name of the Method."""
        return self._name

    @property
    def input_arguments(self):
        """Get the Method's input arguments."""
        return self._input_arguments

    @property
    def output_arguments(self):
        """Get the Method's input arguments."""
        return self._output_arguments

    def add_argument(self, arg: Argument, direction):
        if direction == 'in':
            self._input_arguments.append(arg)
        elif direction == 'out':
            self._output_arguments.append(arg)
        elif direction == 'inout':
            self._input_arguments.append(arg)
            self._output_arguments.append(arg)

    @property
    def errors(self):
        return self._errors

    def add_error(self, error):
        self._errors += [error]

