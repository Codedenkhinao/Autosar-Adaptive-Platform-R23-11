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
from typing import List
from .exception_handling import handle_method_exceptions
from .tree_helper import get_element_or_die, get_element_or_none

from generator.intermediate_model.types.base_type import BaseType
from generator.intermediate_model.types.impl_type import ImplDataType
from generator.intermediate_model.types.structure_impl_type import StructureImplDataType
from generator.intermediate_model.types.enum_impl_type import EnumImplDataType
from generator.intermediate_model.types.linear_vector_impl_type import LinearVectorImplDataType
from generator.intermediate_model.types.array_impl_type import ArrayImplDataType
from generator.intermediate_model.types.map_impl_type import MapImplDataType
from generator.intermediate_model.types.string_impl_type import StringImplDataType

from .autosar_mapping import AUTOSARMapping

from generator.intermediate_model.communication_management.tld_data_id_definition import TlvDataIdDefinition
from generator.intermediate_model.communication_management.transformation_props_to_service_element_mapping \
    import TransformationPropsToServiceInterfaceElementMapping
from generator.intermediate_model.communication_management.ap_someip_transformation_props \
    import ApSomeipTransformationProps


class CppTypesParser:

    def __init__(self, arxml_tree, app_type_parser):
        self._log = logging.getLogger(__name__)
        self.arxml_tree = arxml_tree
        self._apptype_parser = app_type_parser
        self._tp_to_si_elements = None
        self._do_tlv_check = True
        self.__required_sub_elements = []
        self.__handled_elements = []

    @staticmethod
    def get_literal_values(compumethod):
        """
        Takes a Compumethod of catogory TEXTTABLE generates a list over the
        literals and values for an enum
        """

        literals = list()
        compu_scales = compumethod.find_elements_of_type("COMPU-SCALE")
        for compuscale in compu_scales:
            # literal symbols could be named either by SYMBOL, COMPU-CONST/VT
            # or SHORT-LABEL. Order is as per SWS_CM_00425

            # @uptrace{SWS_CM_00425, 0000000000000000000000000000000000000000}
            # TODO: support for "suffix" mentioned in SWS_CM_00425 and then put fingerprint
            literal_name = get_element_or_none(compuscale, "SYMBOL")

            if literal_name is None:
                literal_name = get_element_or_none(compuscale, "COMPU-CONST/VT")

            if literal_name is None:
                literal_name = get_element_or_none(compuscale, "SHORT-LABEL")

            if literal_name is None:
                # @uptrace{SWS_CM_00426, 41db28e1e003de0b7a72750d33f39b521cc4a2d3}
                assert False, "Unable to fetch enum value name for {}".format(compuscale.get_fqn())

            # Only set literalvalue if lowerlimit and upperlimit are equal and both have "closed" interval type.
            # Set to "absent" (i.e. None) if both lowerlimit and upperlimit are absent.
            # Otherwise remove the literal from the table because it fails into category "non-point" and shall be simply skipped.
            literal_value = None
            lower_limit = get_element_or_none(compuscale, "LOWER-LIMIT")
            upper_limit = get_element_or_none(compuscale, "UPPER-LIMIT")
            # @uptrace{SWS_CM_10376, e2729a35895dee9fd984d0a3af0203839e59dd96}
            if (lower_limit is None) and (upper_limit is None):
                # normal case, use the name and do not use the value.
                pass
            elif (lower_limit is not None) and (upper_limit is not None):
                if (lower_limit.get('INTERVAL-TYPE').upper() != "CLOSED"):
                    #non-point literal, flush it from table
                    literal_name = ""
                elif (upper_limit.get('INTERVAL-TYPE').upper() != "CLOSED"):
                    #non-point literal, flush it from table
                    literal_name = ""
                elif lower_limit != upper_limit:
                    #non-point literal, flush it from table
                    literal_name = ""
                else:
                    #everything is fine, pick up the value
                    literal_value = lower_limit
            else:
                #non-point literal, flush it from table
                literal_name = ""

            if literal_name != "":
                literals.append((literal_name, literal_value))

        return literals


    @staticmethod
    def parse_namespaces(namespaces):
        symbol_props = namespaces.find_elements_of_type("SYMBOL-PROPS")
        namespace_list = []

        for symbol_prop in symbol_props:
            if symbol_prop.SYMBOL:
                namespace_list.append(symbol_prop.SYMBOL)
            else:
                namespace_list.append(symbol_prop.SHORT_NAME)
        return [x.lower() for x in namespace_list]


    def get_namespaces(self, cpp_type):
        self._log.debug("Parsing namespaces for C++ type {}".format(cpp_type.SHORT_NAME))
        result = []
        if hasattr(cpp_type, 'NAMESPACES'):
            namespaces = cpp_type.NAMESPACES
            if namespaces is not None:
                result = self.parse_namespaces(namespaces)
        return result


    def _get_data_ids(self, ar_entity: AUTOSARMapping) -> List[TlvDataIdDefinition]:
        self._log.debug("Getting TLV Data Ids for {}".format(ar_entity.get_fqn()))
        tlv_data_id_definition_set_refs = get_element_or_none(ar_entity, "TLV-DATA-ID-DEFINITION-REFS/TLV-DATA-ID-DEFINITION-REF")
        if tlv_data_id_definition_set_refs is None:
            self._log.trace("Returning no TLV Data Ids.")
            return []

        ar_id_defs = []
        for tlv_data_id_definition_set_ref in tlv_data_id_definition_set_refs:
            tlv_data_id_definition_set = self.arxml_tree.find_referable(str(tlv_data_id_definition_set_ref))
            ar_id_defs.extend(get_element_or_none(tlv_data_id_definition_set, "TLV-DATA-ID-DEFINITIONS/TLV-DATA-ID-DEFINITION"))

        for ar_id_def in ar_id_defs:
            self._log.debug("Found TLV Data ID {}".format(ar_id_def.ID))

        tlv_id_defs = [TlvDataIdDefinition(ar_id_def.ID) for ar_id_def in ar_id_defs]
        for ar_def, tlv_def in zip(ar_id_defs, tlv_id_defs):
            tlv_def.impl_type = get_element_or_die(ar_def, "TLV-SUB-ELEMENT-REF")

        return tlv_id_defs


    def _get_transformation_props(self, ar_entity: AUTOSARMapping) -> List[ApSomeipTransformationProps]:
        transformation_props_ref = get_element_or_none(ar_entity, "TRANSFORMATION-PROPS-REF")
        if transformation_props_ref is None:
            return None

        ar_transformation_props = self.arxml_tree.find_referable(transformation_props_ref.text)

        return ApSomeipTransformationProps(get_element_or_die(ar_transformation_props, "SHORT-NAME"),
                                           get_element_or_die(ar_transformation_props, "SIZE-OF-STRUCT-LENGTH-FIELD"))


    def _parse_transformation_props(self) -> List[TransformationPropsToServiceInterfaceElementMapping]:
        ar_tp_to_si_element_mappings = self.arxml_tree.find_elements_of_type("TRANSFORMATION-PROPS-TO-SERVICE-INTERFACE-ELEMENT-MAPPING")

        elements = [TransformationPropsToServiceInterfaceElementMapping(ar_tp_to_si_mapping.SHORT_NAME) for
                    ar_tp_to_si_mapping in ar_tp_to_si_element_mappings]

        for ar_mapping, element in zip(ar_tp_to_si_element_mappings, elements):
            element.data_ids = self._get_data_ids(ar_mapping)
            element.transformation_props = self._get_transformation_props(ar_mapping)
            element.event_references = ar_mapping.find_elements_of_type("EVENT-REF")
            element.method_call_references = ar_mapping.find_elements_of_type("METHOD-CALL-REF")
            element.method_return_references = ar_mapping.find_elements_of_type("METHOD-RETURN-REF")
            element.field_references = ar_mapping.find_elements_of_type("FIELD-REF")
        return elements


    def _get_size_of_struct_length_field(self, ar_struct_type):
        self._log.debug("Getting size of struct {}".format(ar_struct_type.SHORT_NAME))
        if self._tp_to_si_elements is None:
            self._tp_to_si_elements = self._parse_transformation_props()

        # Find the appropriate transformation props for this structure
        # and return with the size_of_struct_length field
        for element_mapping in self._tp_to_si_elements:
            event_method_field_refs = element_mapping.event_references + element_mapping.method_call_references + \
                                        element_mapping.method_return_references + element_mapping.field_references
            for ar_object_with_type_ref in event_method_field_refs:
                ar_event_method_or_field = self.arxml_tree.find_referable(ar_object_with_type_ref.text)
                typeref = get_element_or_none(ar_event_method_or_field, "ARGUMENTS/ARGUMENT-DATA-PROTOTYPE/TYPE-TREF")
                if typeref is None:
                    typeref = get_element_or_die(ar_event_method_or_field, "TYPE-TREF")
                # The interface might reference an ApplicationDataType
                # which needs to be resolved before comparing with the given ar_struct_type
                type_kind = typeref.get('DEST')
                if type_kind.startswith('APPLICATION'):
                    app_type_ref = typeref
                    ar_interface = typeref.getparent().getparent()
                    typeref = self._apptype_parser.get_cpp_from_app_type(app_type_ref, ar_interface)
                    assert typeref is not None, \
                        "Could not resolve {0} {1}. The mapping to {2} is broken.".format(
                        type_kind, app_type_ref, "STD-CPP-IMPLEMENTATION-DATA-TYPE")

                if ar_struct_type.get_fqn() == typeref.text:
                    return element_mapping.transformation_props.size_of_struct_length_field
                
                # The interface might reference a type from one of the nested elements
                ar_type = self.arxml_tree.find_referable(typeref.text)
                subelements = ar_type.find_elements_of_type("CPP-IMPLEMENTATION-DATA-TYPE-ELEMENT")
                for subelement in subelements:
                    # its a struct
                    # subelements
                    if get_element_or_none(subelement, "CATEGORY") == "STRUCTURE":
                        sub_subelements = subelement.find_elements_of_type("CPP-IMPLEMENTATION-DATA-TYPE-ELEMENT")
                        if sub_subelements is not None and sub_subelements:
                            for elem in sub_subelements:
                                if elem not in subelements:
                                    if ar_struct_type.get_fqn() == elem.get_fqn():
                                        return element_mapping.transformation_props.size_of_struct_length_field
                                    subelements.append(elem)
                    # its a vector
                    elif get_element_or_none(subelement, "CATEGORY") == "VECTOR":
                        sub_subelements = get_element_or_none(subelement, "TEMPLATE-ARGUMENTS/CPP-TEMPLATE-ARGUMENT/TEMPLATE-TYPE-REF")
                        if sub_subelements != None:
                            if sub_subelements not in subelements:
                                if ar_struct_type.get_fqn() == sub_subelements.text:
                                    return element_mapping.transformation_props.size_of_struct_length_field
                                subtype = self.arxml_tree.find_referable(sub_subelements.text)
                                if subtype != None:
                                    subelements.append(subtype)
                    # its the end type
                    else: 
                        subelement_typeref = get_element_or_none(subelement, "TYPE-REFERENCE/TYPE-REFERENCE-REF")
                        if subelement_typeref != None:
                            subtype = self.arxml_tree.find_referable(subelement_typeref.text)
                            if subtype != None:
                                subelements.append(subtype)
                            if ar_struct_type.get_fqn() == subelement_typeref.text:
                                return element_mapping.transformation_props.size_of_struct_length_field
        # In case of no transformation props: return with 0 which means no length field is needed.
        return 0


    def _get_tlv_data_id(self, ar_cpp_impl_data_type):
        self._log.debug("Getting TLV-DATA-ID for data type {}".format(ar_cpp_impl_data_type.get_fqn()))
        if self._tp_to_si_elements is None:
            self._tp_to_si_elements = self._parse_transformation_props()

        for element_mapping in self._tp_to_si_elements:
            for data_id in element_mapping.data_ids:
                if data_id.impl_type == ar_cpp_impl_data_type.get_fqn():
                    return data_id.id
        return None


    def _get_structure_cpp_type(self, ar_type, namespace):
        self._log.debug("Constructing a struct instance for type {}".format(ar_type.SHORT_NAME))
        subelements = list()
        subelems = get_element_or_die(ar_type, "SUB-ELEMENTS/CPP-IMPLEMENTATION-DATA-TYPE-ELEMENT")
        data_id_counter = 0
        for elem in subelems:
            subelemtyperef = get_element_or_die(elem, "TYPE-REFERENCE/TYPE-REFERENCE-REF")
            ar_element_type = self.arxml_tree.find_referable(subelemtyperef.text)
            element_type = self._get_cpp_type(ar_element_type)
            ar_optional = get_element_or_none(elem, "IS-OPTIONAL")
            is_optional = ar_optional and ar_optional.text.upper() == "TRUE"
            data_id = self._get_tlv_data_id(elem)
            if data_id is not None:
                data_id_counter += 1
            subelement_tuple = ((str(elem.SHORT_NAME)), element_type, is_optional, data_id)
            subelements.append(subelement_tuple)
            self.__required_sub_elements.append(subelemtyperef.text)

        # Check TLV data ids. All sub elements shall be tlv encoded if there is at least one member with data id.
        if self._do_tlv_check and len(subelems) != data_id_counter and data_id_counter != 0:
            raise AssertionError(
                "All sub elements shall be referenced by a tlv data id. Location: " + ar_type.get_fqn())

        structure_cpp_type = StructureImplDataType(ar_type.SHORT_NAME,
                                                   self._get_cpp_type_emitter(ar_type),
                                                   subelements,
                                                   namespace)
        if self._do_tlv_check and data_id_counter > 0:
            structure_cpp_type.size_of_struct_length_field = self._get_size_of_struct_length_field(ar_type)
        else: 
            # structure doesnt need a length field
            structure_cpp_type.size_of_struct_length_field = 0

        # Check length field size availability. The size of struct length field size is mandatory in case of TLV.
        if self._do_tlv_check and data_id_counter > 0 and structure_cpp_type.size_of_struct_length_field == 0:
            raise AssertionError("Size of struct length field size shall be configured for: " + ar_type.get_fqn())

        # Check data id availability if there is any optional member.
        if self._do_tlv_check and structure_cpp_type.has_optional and data_id_counter == 0:
            raise AssertionError(
                "All sub elements shall be referenced by a tlv data id. Location: " + ar_type.get_fqn())

        return structure_cpp_type


    def _get_invalid_value(self, ar_type, real_type):

        if real_type is None:
            typename = "StringImplDataType"
            assert ar_type.CATEGORY == "STRING", "unexpected usage of invalid_value getter, type category = {}".format(ar_type.CATEGORY)
        else:
            typename = real_type.__class__.__name__

        result = None
        if typename == "BaseType":
            value = get_element_or_none(ar_type,"SW-DATA-DEF-PROPS/SW-DATA-DEF-PROPS-VARIANTS/SW-DATA-DEF-PROPS-CONDITIONAL/INVALID-VALUE/NUMERICAL-VALUE-SPECIFICATION/VALUE")
            if value is not None:
                result = value.text
        elif typename == "StringImplDataType":
            value = get_element_or_none(ar_type,"SW-DATA-DEF-PROPS/SW-DATA-DEF-PROPS-VARIANTS/SW-DATA-DEF-PROPS-CONDITIONAL/INVALID-VALUE/TEXT-VALUE-SPECIFICATION/VALUE")
            if value is not None:
                result = value.text
        else:
            self._log.debug("No support for InvalidValue for type {}".format(typename))

        return result


    def _get_enum_or_none(self, ar_type, namespace):
        self._log.debug("Constructing enum instance for type {}".format(ar_type.SHORT_NAME))
        compumethod_ref = get_element_or_none(ar_type,
            "SW-DATA-DEF-PROPS/SW-DATA-DEF-PROPS-VARIANTS/SW-DATA-DEF-PROPS-CONDITIONAL/COMPU-METHOD-REF")

        if compumethod_ref is None:
            return None

        assert len(compumethod_ref) == 1, \
            "Only one table of values expected for {}".format(ar_type)
        assert compumethod_ref.get('DEST') == 'COMPU-METHOD', \
            "COMPU-METHOD-REF must point to COMPU-METHOD ({})".format(ar_type)
        compumethod = self.arxml_tree.find_referable(compumethod_ref.text)
        assert compumethod is not None, \
            "unable to resolve COMPU-METHOD-REF for {}".format(ar_type)

        category = get_element_or_die(compumethod, "CATEGORY")

        self._log.debug(
            "compumethod NAME='%s' CATEGORY='%s'",
            compumethod.SHORT_NAME, category)

        if category != "TEXTTABLE":
            return None

        literal_table = self.get_literal_values(compumethod)

        enum_type_ref = get_element_or_die(ar_type, "TYPE-REFERENCE-REF")
        assert enum_type_ref.get('DEST') == 'STD-CPP-IMPLEMENTATION-DATA-TYPE', \
            "TYPE-REFERENCE-REF must point to STD-CPP-IMPLEMENTATION-DATA-TYPE ({})".format(ar_type)

        basetyperef = self._get_cpp_type(enum_type_ref)
        self._log.debug("enum CPP TYPE NAME='%s'", basetyperef.name)

        return EnumImplDataType(ar_type.SHORT_NAME,
                                self._get_cpp_type_emitter(ar_type),
                                basetyperef,
                                literal_table,
                                namespace)


    def _get_plain_typeref(self, ar_type, namespace):
        typeref_cpptype_ref = get_element_or_die(ar_type, "TYPE-REFERENCE-REF")
        assert typeref_cpptype_ref.get('DEST') == 'STD-CPP-IMPLEMENTATION-DATA-TYPE', \
            "TYPE-REFERENCE-REF must point to STD-CPP-IMPLEMENTATION-DATA-TYPE ({})".format(ar_type)

        typeref_cpp_type = self._get_cpp_type(typeref_cpptype_ref[0])
        self._log.debug(
            "typeref cpp TYPE NAME='%s' typeref BASE_TYPE='%s'", ar_type.SHORT_NAME, typeref_cpp_type.name)

        return ImplDataType(ar_type.SHORT_NAME,
                            self._get_cpp_type_emitter(ar_type),
                            [typeref_cpp_type],
                            namespace,
                            self._get_invalid_value(ar_type, typeref_cpp_type.final_type))


    @handle_method_exceptions(error_string_template="{exception_text}")
    def _get_typeref_cpp_type(self, ar_type, namespace):
        enum_datatype = self._get_enum_or_none(ar_type, namespace)

        if enum_datatype:
            return enum_datatype

        return self._get_plain_typeref(ar_type, namespace)


    def _get_vector_cpp_type(self, ar_type, namespace):
        self._log.debug("Constructing vector instance for type {}".format(ar_type.SHORT_NAME))
        template_args = get_element_or_die(ar_type, "TEMPLATE-ARGUMENTS/CPP-TEMPLATE-ARGUMENT")
        assert len(template_args) in [1, 2], "One or two template argument(s) expected for {0}".format(ar_type)
        element_type_ref = get_element_or_die(template_args[0], "TEMPLATE-TYPE-REF")
        ar_element_type = self.arxml_tree.find_referable(element_type_ref.text)
        element_type = self._get_cpp_type(ar_element_type)
        allocator = None
        assert len(template_args) == 1, "allocator found, handle this for {0}".format(ar_type)
        return LinearVectorImplDataType(ar_type.SHORT_NAME,
                                        self._get_cpp_type_emitter(ar_type),
                                        element_type,
                                        allocator,
                                        namespace)


    def _get_array_cpp_type(self, ar_type, namespace):
        self._log.debug("Constructing array instance for type {}".format(ar_type.SHORT_NAME))
        array_size = get_element_or_die(ar_type, "ARRAY-SIZE")
        template_args = get_element_or_die(ar_type, "TEMPLATE-ARGUMENTS/CPP-TEMPLATE-ARGUMENT")
        assert len(template_args) in [1, 2], "One or two template argument(s) expected for {0}".format(ar_type)
        element_type_ref = get_element_or_die(template_args[0], "TEMPLATE-TYPE-REF")
        ar_element_type = self.arxml_tree.find_referable(element_type_ref.text)
        element_type = self._get_cpp_type(ar_element_type)
        assert len(template_args) == 1, "allocator found, handle this for {0}".format(ar_type)
        return ArrayImplDataType(ar_type.SHORT_NAME,
                                 self._get_cpp_type_emitter(ar_type),
                                 element_type,
                                 array_size,
                                 namespace)


    def _get_map_cpp_type(self, ar_type, namespace):
        self._log.debug("Constructing map instance for type {}".format(ar_type.SHORT_NAME))
        template_args = get_element_or_die(ar_type, "TEMPLATE-ARGUMENTS/CPP-TEMPLATE-ARGUMENT")
        assert len(template_args) in [2, 3], "2 or 3 template arguments expected for {0}".format(ar_type)
        key_type_ref   = get_element_or_die(template_args[0], "TEMPLATE-TYPE-REF")
        value_type_ref = get_element_or_die(template_args[1], "TEMPLATE-TYPE-REF")
        ar_key_type   = self.arxml_tree.find_referable(key_type_ref.text)
        ar_value_type = self.arxml_tree.find_referable(value_type_ref.text)
        key_type = self._get_cpp_type(ar_key_type)
        value_type = self._get_cpp_type(ar_value_type)
        assert len(template_args) == 2, "allocator found, handle this for {0}".format(ar_type)
        return MapImplDataType(ar_type.SHORT_NAME,
                               self._get_cpp_type_emitter(ar_type),
                               key_type,
                               value_type,
                               namespace)


    def _get_cpp_type_emitter(self, ar_type):
        self._log.debug("Getting the TYPE-EMITTER for type {}".format(ar_type.SHORT_NAME))
        type_emitter = ""
        if hasattr(ar_type, "TYPE_EMITTER"):
            type_emitter = str(ar_type.TYPE_EMITTER).strip()
        return type_emitter


    def _get_string_type(self, ar_type, namespace):
        self._log.debug("Constructing string instance for type {}".format(ar_type.SHORT_NAME))
        return StringImplDataType(
            ar_type.SHORT_NAME,
            self._get_cpp_type_emitter(ar_type),
            1,
            namespace,
            self._get_invalid_value(ar_type, None)
        )


    def _get_value_type(self, ar_type, namespace):
        self._log.debug("Constructing Value type instance for type {}".format(ar_type.SHORT_NAME))
        return BaseType(
            ar_type.SHORT_NAME,
            self._get_cpp_type_emitter(ar_type)
        )

    def get_and_reset_required_types(self):
        temp = self.__required_sub_elements.copy()
        self.__required_sub_elements.clear()
        return temp

    def _update_loop_detection(self, ar_type_ref):
        assert ar_type_ref not in self.__handled_elements, \
            "Unable to resolve type {0}. A dependency on a type that in turn depends on this type exists".format(ar_type_ref)
        self.__handled_elements.append(ar_type_ref)

    def _remove_from_loop_detection(self, ar_type_ref):
        if ar_type_ref in self.__handled_elements:
            self.__handled_elements.remove(ar_type_ref)

    def _get_cpp_type(self, ar_type_ref):
        self._log.debug("Getting the C++ type instance for type {}".format(str(ar_type_ref)))
        ar_type = self.arxml_tree.find_referable(str(ar_type_ref))
        namespaces = self.get_namespaces(ar_type)

        self._update_loop_detection(ar_type_ref)

        cpp_type = None
        if ar_type.CATEGORY == 'STRUCTURE':
            cpp_type = self._get_structure_cpp_type(ar_type, namespaces)
        elif ar_type.CATEGORY == 'TYPE_REFERENCE':
            cpp_type = self._get_typeref_cpp_type(ar_type, namespaces)
        elif ar_type.CATEGORY == 'VECTOR':
            cpp_type = self._get_vector_cpp_type(ar_type, namespaces)
        elif ar_type.CATEGORY == 'ARRAY':
            cpp_type = self._get_array_cpp_type(ar_type, namespaces)
        elif ar_type.CATEGORY == 'ASSOCIATIVE_MAP':
            cpp_type = self._get_map_cpp_type(ar_type, namespaces)
        elif ar_type.CATEGORY == 'STRING':
            cpp_type = self._get_string_type(ar_type, namespaces)
        elif ar_type.CATEGORY == 'VALUE':
            cpp_type = self._get_value_type(ar_type, namespaces)
        else:
            assert False, "Unknown type category"

        self._remove_from_loop_detection(ar_type_ref)
        return cpp_type

    def get_cpp_type(self, ar_type_ref):
        self.__handled_elements.clear()
        return self._get_cpp_type(ar_type_ref)

