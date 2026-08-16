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

from generator.parser.tree_helper import get_element_or_die, get_element_or_none
from generator.parser.autosar_mapping import AUTOSARMapping
from generator.intermediate_model.communication_management.tld_data_id_definition import TlvDataIdDefinition
from generator.parser.cpp_impltypes import CppTypesParser as CppTypesParser_v48

from typing import List

class CppTypesParser_v50(CppTypesParser_v48):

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
            tlv_def.impl_type = get_element_or_die(ar_def, "TLV-IMPLEMENTATION-DATA-TYPE-ELEMENT-REF")

        return tlv_id_defs
