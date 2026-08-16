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


import logging
from .exception_handling import handle_method_exceptions
from .tree_helper import get_element_or_die, get_element_or_none, short_name
from .cpp_impltypes import CppTypesParser # for parse_namespaces


from generator.intermediate_model.types.base_type import BaseType
from generator.intermediate_model.types.impl_type import ImplDataType
from generator.intermediate_model.types.structure_impl_type import StructureImplDataType
from generator.intermediate_model.types.enum_impl_type import EnumImplDataType
from generator.intermediate_model.types.allocator import Allocator
from generator.intermediate_model.types.linear_vector_impl_type import LinearVectorImplDataType
from generator.intermediate_model.types.array_impl_type import ArrayImplDataType
from generator.intermediate_model.types.map_impl_type import MapImplDataType
from generator.intermediate_model.types.string_impl_type import StringImplDataType


class ImplTypesParser:

    def __init__(self, arxml_tree, package_path_fallback):
        self._log = logging.getLogger(__name__)
        self.arxml_tree = arxml_tree
        self._package_path_fallback = package_path_fallback


    def _get_impl_type_namespaces(self, impl_type):
        """Get the namespace of an impl type as a list"""
        impl_type_ext = self.arxml_tree.find_elements_of_type(
            "IMPLEMENTATION-DATA-TYPE-EXTENSION",
            accept=lambda e: str(
                e.IMPLEMENTATION_DATA_TYPE_REF) == impl_type.get_fqn())

        if impl_type_ext is not None and len(impl_type_ext) == 1:
            if hasattr(impl_type_ext[0], 'NAMESPACES'):
                namespaces = impl_type_ext[0].NAMESPACES
                return CppTypesParser.parse_namespaces(namespaces)
        else:
            if len(impl_type_ext) > 1:
                self._log.warning("More than 1 extension found for {}!".format(impl_type.get_fqn()))
                return []

        if self._package_path_fallback:
            self._log.warning("No namespaces were found in the following Implementation Type {}! "
                              "Fallback to Packages hierarchy".format(impl_type.SHORT_NAME))
            return impl_type.get_parent_package_hierarchy_as_list()
        else:
            self._log.warning("No namespaces were found in the following Implementation Type {}"
                              .format(impl_type.SHORT_NAME))
            return []


    def _get_structure_impl_type(self, ar_type, namespace):
        """
        Creates and populates a StructureImplDataType object including
        subelements
        """
        self._log.debug("Creating an Struct Implementation Type from {}".format(ar_type.get_fqn()))
        subelements = list()
        subelems = ar_type.find_elements_of_type("IMPLEMENTATION-DATA-TYPE-ELEMENT")
        for elem in subelems:
            subelemtyperef = elem.find_elements_of_type("IMPLEMENTATION-DATA-TYPE-REF")
            if subelemtyperef:
                self._log.debug(
                    "SUBELEMENT='%s' '%s'", str(elem.SHORT_NAME),
                    subelemtyperef[0])
            elem_type_refs = elem.find_elements_of_type(
                "IMPLEMENTATION-DATA-TYPE-REF", DEST="IMPLEMENTATION-DATA-TYPE")
            if elem_type_refs:
                basetyperef = self.get_impl_type(elem_type_refs[0])

            subelement_tuple = ((str(elem.SHORT_NAME)), basetyperef, False, None)
            subelements.append(subelement_tuple)
        return StructureImplDataType(ar_type.SHORT_NAME,
                                     None,
                                     subelements,
                                     namespace)




    def _get_enum_or_none(self, ar_type, namespace):
        self._log.debug("Creating an Enum Implementation Type from {}".format(ar_type.get_fqn()))
        compumethod_ref = get_element_or_none(ar_type, "SW-DATA-DEF-PROPS/SW-DATA-DEF-PROPS-VARIANTS/SW-DATA-DEF-PROPS-CONDITIONAL/COMPU-METHOD-REF")

        if compumethod_ref is None:
            return None

        # There should be only one Compumethod.
        compumethod = self.arxml_tree.find_referable(compumethod_ref.text)
        assert compumethod is not None, \
            "unable to resolve COMPU-METHOD-REF for {}".format(ar_type)

        category = get_element_or_die(compumethod, "CATEGORY")

        self._log.debug(
            "compumethod NAME='%s' CATEGORY='%s'",
            compumethod.SHORT_NAME, category)

        if category != "TEXTTABLE":
            return None


        literal_table = CppTypesParser.get_literal_values(compumethod)

        enum_impltype_ref = get_element_or_die(ar_type, "SW-DATA-DEF-PROPS/SW-DATA-DEF-PROPS-VARIANTS/SW-DATA-DEF-PROPS-CONDITIONAL/IMPLEMENTATION-DATA-TYPE-REF")
        basetyperef = self.get_impl_type(enum_impltype_ref)
        self._log.debug("enum IMPL TYPE NAME='%s'", basetyperef.name)

        return EnumImplDataType(ar_type.SHORT_NAME,
                                None,
                                basetyperef,
                                literal_table,
                                namespace)



    def _get_plain_typeref(self, ar_type, namespace):
        typeref_impltype_ref = get_element_or_die(ar_type, "SW-DATA-DEF-PROPS/SW-DATA-DEF-PROPS-VARIANTS/SW-DATA-DEF-PROPS-CONDITIONAL/IMPLEMENTATION-DATA-TYPE-REF")

        typeref_impl_type = self.get_impl_type(typeref_impltype_ref)

        self._log.debug(
            "typeref IMPL TYPE NAME='%s' typeref BASE_TYPE='%s'",
            ar_type.SHORT_NAME, typeref_impl_type.name)

        return ImplDataType(ar_type.SHORT_NAME,
                            None,
                            [typeref_impl_type],
                            namespace)


    def _get_typeref_impl_type(self, ar_type, namespace):
        enum_datatype = self._get_enum_or_none(ar_type, namespace)

        if enum_datatype:
            return enum_datatype

        return self._get_plain_typeref(ar_type, namespace)


    def _get_vector_impl_type(self, ar_type, namespace):
        """
        Creates and populates a LinearVectorImplDataType object for a
        Vector type.
        """
        self._log.debug("Creating a Vector Implementation Type from {}".format(ar_type.get_fqn()))
        allocator = Allocator.MAX_HEAP_SIZE
        subelems = ar_type.find_elements_of_type("IMPLEMENTATION-DATA-TYPE-ELEMENT")
        if subelems:
            subelemtyperef = subelems[0].find_elements_of_type(
                "IMPLEMENTATION-DATA-TYPE-REF")
            if subelemtyperef:
                subelemtypename = subelemtyperef[0]

            self._log.debug("VECTOR ELEMENT TYPE='%s'", subelemtyperef[0])

            elem_type_refs = subelems[0].find_elements_of_type(
                "IMPLEMENTATION-DATA-TYPE-REF", DEST="IMPLEMENTATION-DATA-TYPE")
            if elem_type_refs:
                basetyperef = self.get_impl_type(elem_type_refs[0])

        return LinearVectorImplDataType(ar_type.SHORT_NAME,
                                        None,
                                        basetyperef,
                                        allocator,
                                        namespace)


    def _get_array_impl_type(self, ar_type, namespace):
        """
        Creates and pupulates a ArrayImplDataType object.
        """
        self._log.debug("Creating an Array Implementation Type from {}".format(ar_type.get_fqn()))
        subelems = ar_type.find_elements_of_type("IMPLEMENTATION-DATA-TYPE-ELEMENT")
        if subelems:
            subelemtyperef = subelems[0].find_elements_of_type(
                "IMPLEMENTATION-DATA-TYPE-REF")
            if subelemtyperef:
                subelemtypename = subelemtyperef[0]

            self._log.debug("ARRAY ELEMENT TYPE='%s'", subelemtyperef[0])

            elem_type_refs = subelems[0].find_elements_of_type(
                "IMPLEMENTATION-DATA-TYPE-REF", DEST="IMPLEMENTATION-DATA-TYPE")
            if elem_type_refs:
                basetyperef = self.get_impl_type(elem_type_refs[0])

            array_size = subelems[0].find_elements_of_type("_ARRAY_SIZE")
            assert array_size, \
                'Array size required. ' + ar_type.get_fqn()
            arraysize = array_size[0]
        return ArrayImplDataType(ar_type.SHORT_NAME,
                                 None,
                                 basetyperef,
                                 arraysize,
                                 namespace)


    def _get_map_impl_type(self, ar_type, namespace):
        """
        Creates and populates an MapImplDataType object.
        """
        self._log.debug("Creating a Map Implementation Type from {}".format(ar_type.get_fqn()))
        subelems = ar_type.find_elements_of_type("IMPLEMENTATION-DATA-TYPE-ELEMENT")
        assert len(subelems) == 2, \
            'Wrong number of sub-elements for type: ' + ar_type.get_fqn()
        key_type = None
        for elem in subelems:
            subelemtyperef = elem.find_elements_of_type("IMPLEMENTATION-DATA-TYPE-REF")
            if subelemtyperef:
                self._log.debug(
                    "SUBELEMENT='%s' '%s'",
                    str(elem.SHORT_NAME), subelemtyperef[0])
            elem_type_refs = elem.find_elements_of_type(
                "IMPLEMENTATION-DATA-TYPE-REF", DEST="IMPLEMENTATION-DATA-TYPE")
            if elem_type_refs:
                basetyperef = self.get_impl_type(elem_type_refs[0])

            if key_type is None:
                key_type = basetyperef
            else:
                value_type = basetyperef
        return MapImplDataType(ar_type.SHORT_NAME,
                               None,
                               key_type,
                               value_type,
                               namespace)


    def get_impl_type(self, ar_type_ref):
        """Get the impl type from the type reference"""
        ar_type = self.arxml_tree.find_referable(str(ar_type_ref))
        namespace = self._get_impl_type_namespaces(ar_type)
        self._log.debug(
            "CATEGORY='%s' '%s'", str(ar_type.CATEGORY),
            str(ar_type.SHORT_NAME))
        if ar_type.CATEGORY == 'STRUCTURE':
            return self._get_structure_impl_type(ar_type, namespace)
        elif ar_type.CATEGORY == 'TYPE_REFERENCE':
            return self._get_typeref_impl_type(ar_type, namespace)
        elif ar_type.CATEGORY == 'VECTOR':
            return self._get_vector_impl_type(ar_type, namespace)
        elif ar_type.CATEGORY == 'ARRAY':
            return self._get_array_impl_type(ar_type, namespace)
        elif ar_type.CATEGORY == 'ASSOCIATIVE_MAP':
            return self._get_map_impl_type(ar_type, namespace)
        elif ar_type.CATEGORY == 'STRING':
            impl_type = StringImplDataType(ar_type.SHORT_NAME,
                                           None,
                                           1,
                                           namespace,
                                           None)
        elif ar_type.CATEGORY == 'VALUE':
            base_type_ref = get_element_or_die(ar_type,
                                               "SW-DATA-DEF-PROPS"
                                               "/SW-DATA-DEF-PROPS-VARIANTS"
                                               "/SW-DATA-DEF-PROPS-CONDITIONAL"
                                               "/BASE-TYPE-REF")
            base_type_name = short_name(base_type_ref)
            impl_type = ImplDataType(ar_type.SHORT_NAME,
                                     None,
                                     [BaseType(base_type_name, None)],
                                     namespace)
        else:
            assert False, "Unknown type category"

        return impl_type

