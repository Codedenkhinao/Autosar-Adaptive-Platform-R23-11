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

from generator.intermediate_model.execution_management.swpackage import SwPackage
from generator.intermediate_model.execution_management.swcluster import SwCluster
from generator.views.swpackage_view import SwPackageView
from generator.views.swcluster_view import SwClusterView
from generator.parser.tree_helper import float_as_stripped_str, get_element, get_element_or_die, get_element_or_none, positive_int, to_list, to_str, to_nanoseconds, to_camelCase

class SwclSwpBuilder():
    def __init__(self, model):
        self.model = model
        self._log = logging.getLogger(__name__)

    def get_sw_clusters_views(self, swcl_list):
        self._log.info("Getting SoftwareCluster Views from SoftwareClusterList.")
        swcls = [SwClusterView(swcl) for swcl in self._get_sw_clusters(swcl_list)]
        return swcls

    def get_sw_packages_views(self, swp_list):
        self._log.info("Getting SoftwarePackge Views from SoftwarePackageList.")
        swps = [SwPackageView(swp) for swp in self._get_sw_packages(swp_list)]
        return swps

    def _get_contained_processes(self, swcl):
        self._log.debug("Getting contained Processes from SoftwareCluster {}".format(swcl.get_fqn()))
        ar_contained_processes_refs = get_element_or_none(swcl, "CONTAINED-PROCESS-REFS/CONTAINED-PROCESS-REF")
        return [ar_contained_process_ref.text for ar_contained_process_ref in to_list(ar_contained_processes_refs)]


    def _get_type_approval(self, swcl):
        self._log.debug("Getting TYPE-APPROVAL from SoftwareCluster {}".format(swcl.get_fqn()))
        ar_type_approval = get_element_or_none(swcl, "TYPE-APPROVAL")
        return ar_type_approval

    def _get_swcl_dependencyFormula(self, ar_part):
        result = {}
        ar_part_operator = get_element_or_none(ar_part, "OPERATOR")
        ar_swcl_compare_conditions = get_element_or_none(ar_part,
                                                         "PARTS/SOFTWARE-CLUSTER-DEPENDENCY-COMPARE-CONDITION")
        ar_swcl_compare_conditions = to_list(ar_swcl_compare_conditions)
        ar_compare_conditions = []
        for ar_swcl_compare_condition in ar_swcl_compare_conditions:
            md_ar_compare_conditions = self._get_swcl_compare_conditions(ar_swcl_compare_condition)
            ar_compare_conditions.append(md_ar_compare_conditions)

        if ar_part_operator:
            result["operator"] = to_camelCase(ar_part_operator.text)

        if ar_compare_conditions:
            result["parts"] = ar_compare_conditions

        return result

    def _get_swcl_compare_conditions(self, ar_swcl_compare_condition):
        result = {"considerBuildNumber":None}
        ar_swcl_ref = get_element_or_none(ar_swcl_compare_condition, "SOFTWARE-CLUSTER-REF")

        result["compareType"] = self._get_symbol_for_compareType((get_element_or_die(ar_swcl_compare_condition, "COMPARE-TYPE").text))
        result["considerBuildNumber"] = get_element_or_die(ar_swcl_compare_condition, "CONSIDER-BUILD-NUMBER")
        if ar_swcl_ref:
            ar_swcl_name = self.model.find_referable(ar_swcl_ref.text)
            result["shortName"] = ar_swcl_name.SHORT_NAME
        result["version"] = get_element_or_die(ar_swcl_compare_condition, "VERSION")

        return result

    def _get_symbol_for_compareType(self, ar_swcl_compare_condition_compareType):
        if ar_swcl_compare_condition_compareType == "IS-EQUAL":
            return "="
        elif ar_swcl_compare_condition_compareType == "IS-GREATER-THAN":
            return ">"
        elif ar_swcl_compare_condition_compareType == "IS-LESS-THAN":
            return "<"
        elif ar_swcl_compare_condition_compareType == "IS-GREATER-THAN-OR-EQUAL":
            return ">="
        elif ar_swcl_compare_condition_compareType == "IS-LESS-THAN-OR-EQUAL":
            return "<="

    def _get_conflictsTo(self, swcl):
        result = {}
        self._log.debug("Reading the CONFLICTS-TO settings of SoftwareCluster {}".format(swcl.get_fqn()))
        ar_conflictsTo = get_element_or_none(swcl, "CONFLICTS-TO")
        ar_conflictsTo_operator = get_element_or_none(ar_conflictsTo, "OPERATOR")
        ar_conflictTo_parts = get_element_or_none(ar_conflictsTo, "PARTS/SOFTWARE-CLUSTER-DEPENDENCY-FORMULA")
        ar_conflictTo_parts = to_list(ar_conflictTo_parts)
        ar_parts = []
        for ar_conflictTo_part in ar_conflictTo_parts:
            md_ar_parts = self._get_swcl_dependencyFormula(ar_conflictTo_part)
            ar_parts.append(md_ar_parts)

        if ar_conflictsTo_operator:
            result["operator"] = to_camelCase(ar_conflictsTo_operator.text)

        if ar_parts:
            result["parts"] = ar_parts

        return result

    def _get_dependsOn(self, swcl):
        result = {}
        self._log.debug("Reading the DEPENDS-ON settings of SoftwareCluster {}".format(swcl.get_fqn()))
        ar_dependsOn = get_element_or_none(swcl, "DEPENDS-ON")
        ar_dependsOn_operator = get_element_or_none(ar_dependsOn, "OPERATOR")
        ar_dependsOn_parts = get_element_or_none(ar_dependsOn, "PARTS/SOFTWARE-CLUSTER-DEPENDENCY-FORMULA")
        ar_dependsOn_parts = to_list(ar_dependsOn_parts)
        ar_parts = []
        for ar_dependsOn_part in ar_dependsOn_parts:
            md_ar_parts = self._get_swcl_dependencyFormula(ar_dependsOn_part)
            ar_parts.append(md_ar_parts)

        if ar_dependsOn_operator:
            result["operator"] = to_camelCase(ar_dependsOn_operator.text)

        if ar_parts:
            result["parts"] = ar_parts

        return result

    def _get_sw_clusters(self, swcl_list):
        self._log.trace("Reading the SoftwareClusters from a SoftwareClusterList.")
        ar_swclusters = self.model.find_elements_of_type('SOFTWARE-CLUSTER')
        swclusters = []
        for ar_swcluster in ar_swclusters:
            fqn = ar_swcluster.get_fqn()
            self._log.info("Parse configuration of SoftwareCluster {}".format(fqn))
            if fqn in swcl_list:
                swclusters.append(
                    SwCluster(
                        fqn,
                        category = get_element_or_none(ar_swcluster, "CATEGORY"),
                        claimed_fgs=self._get_claimed_fgs(ar_swcluster),
                        contained_processes=self._get_contained_processes(ar_swcluster),
                        licenses=[],
                        conflictsTo=self._get_conflictsTo(ar_swcluster),
                        dependsOn=self._get_dependsOn(ar_swcluster),
                        typeApproval=self._get_type_approval(ar_swcluster),
                        vendorId = get_element_or_die(ar_swcluster, "VENDOR-ID"),
                        vendorSignature = "vendor.crt",
                        version= (get_element_or_die(ar_swcluster, "VERSION")).text
                    )
                )
        return swclusters

    def _get_claimed_fgs(self, swcl):
        self._log.debug("Getting the claimed FunctionGroups of SoftwareCluster {}".format(swcl.get_fqn()))
        result = []
        ar_claimed_function_group_refs = get_element_or_none(swcl, "CLAIMED-FUNCTION-GROUP-REFS/CLAIMED-FUNCTION-GROUP-REF")
        ar_claimed_function_group_refs = to_list(ar_claimed_function_group_refs)
        for ar_claimed_function_group_ref in ar_claimed_function_group_refs:
            self._log.debug("Found claimed FunctionGroup {} in SoftwareCluster {}"
                            .format(ar_claimed_function_group_ref.text, swcl.get_fqn()))
            result.append(ar_claimed_function_group_ref.text)
        return result

    def _get_sw_packages(self, swp_list):
        self._log.trace("Parsing SoftwarePackages in a SoftwarePackageList.")
        ar_swpackages = self.model.find_elements_of_type('SOFTWARE-PACKAGE')
        swpackages = []
        for ar_swpackage in ar_swpackages:
            fqn = ar_swpackage.get_fqn()
            self._log.info("Parsing configuration of SoftwarePackage {}".format(fqn))
            if fqn in swp_list:
                swpackages.append(
                    SwPackage(
                        fqn,
                        actionType=get_element_or_die(ar_swpackage, "ACTION-TYPE"),
                        activationAction=get_element_or_none(ar_swpackage, "ACTIVATION-ACTION"),
                        compressedSize=positive_int(get_element_or_die(ar_swpackage, "COMPRESSED-SOFTWARE-PACKAGE-SIZE")),
                        minimumSupportedUCMVersion=get_element_or_die(ar_swpackage, "MINIMUM-SUPPORTED-UCM-VERSION"),
                        packagerId=get_element_or_die(ar_swpackage, "PACKAGER-ID"),
                        packagerSignature="packager.crt",
                        softwareCluster=get_element_or_die(ar_swpackage, "SOFTWARE-CLUSTER-REF").text,
                        uncompressedSize=positive_int(get_element_or_die(ar_swpackage, "UNCOMPRESSED-SOFTWARE-CLUSTER-SIZE"))
                    )
                )
        return swpackages

