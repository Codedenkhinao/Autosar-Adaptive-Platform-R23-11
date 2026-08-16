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
ARXML parser.
"""

import logging
import sys
import os
import glob
from lxml import etree, objectify

from generator.parser.autosar_mapping import AUTOSARMapping
from generator.parser import TEXT_ENCODING
from generator.parser.arxml_merger import AUTOSARTypesSet
from generator.parser.tree_helper import get_schema_from_file


class LxmlPreparser:
    """
    Creates lxml parsers and checks input ARXMLs against a given schema
    """

    def __init__(self):
        self._log = logging.getLogger(__name__)
        self._schema = None

    def _get_parser(self):
        """
        Convenience function to get the XMLParser from etree
        :return: etree.XMLParser
        """
        xml_parser = etree.XMLParser(remove_comments=True, remove_blank_text=True)

        xml_parser.setElementClassLookup(
            objectify.ObjectifyElementClassLookup(tree_class=AUTOSARMapping))

        return xml_parser

    def _set_schema_for_validation(self, schema_file):
        self._log.info("Setting schema file {} for ARXML validation.".format({schema_file}))
        self._schema = etree.XMLSchema(file = open(schema_file, encoding='utf-8'))
        self._schema_file = schema_file

    def _validate(self, filename):
        """
        Validates an ARXML file against [cached] schema
        """
        assert self._schema is not None, "schema must be set before any validation"
        assert os.path.isfile(filename), "file {} does not exist".format(filename)
        root = etree.parse(open(filename, encoding='utf-8')).getroot()
        self._log.debug("Started ARXML validation. Schema %s will be used", self._schema_file)

        if self._schema.validate(root):
            self._log.info("ARXML validation successfully finished. SOURCE=%s", filename)
        else:
            self._log.error("ARXML validation failed! SCHEMA=%s SOURCE=%s", self._schema_file, filename)
            for error in self._schema.error_log:
                self._log.error("line:%d %s", error.line, error.message)
            sys.exit("XML validation failed!")

    def _create_file_list(self, content):
        self._log.debug("Creating a list of input files.")
        filelist = list()
        for file_arg in content:
            if os.path.isdir(file_arg):
                # Directory parameter. Create list of all arxml files in the directory
                files = [arg for arg in glob.glob(file_arg + "/*.arxml*")]
            elif '*' in file_arg:
                # Handle wildcard to create list
                files = [arg for arg in glob.glob(file_arg)]
            else:
                # File name
                files = [file_arg]

            for file in files:
                filelist.append(file)
        return filelist

    def _validate_schema_versions(self, files):
        self._log.info("Validating that only one schema version is used in the input files.")
        versions = [get_schema_from_file(file) for file in files]
        if not versions.count(versions[0]) == len(versions):
            self._log.error("ARXML validation failed! Multiple schema versions detected.")
            sys.exit("XML validation failed!")
        
    def parse(self, files, skip_reference_checking) -> objectify.ObjectifiedElement:
        """
        Parses ARXML files list
        :param files: list of files to process
        :return: objectify.ObjectifiedElement
        """
        real_list_of_files = self._create_file_list(files)
        assert len(real_list_of_files) > 0, \
            ("Wildcards processing lead to empty list of files.\n"
            "Original list: {}").format(files)

        self._validate_schema_versions(real_list_of_files)
        
        # pick the first file as schema reference.
        schema_file = get_schema_from_file(real_list_of_files[0])
        self._set_schema_for_validation(schema_file)
        for f in real_list_of_files:
            self._validate(f)

        types_set = AUTOSARTypesSet(schema_file)
        merged_root = types_set.merge_files(real_list_of_files)
        types_set.order_tree(merged_root)

        if not skip_reference_checking:
            hanging_references = merged_root.get_hanging_references()
            assert len(hanging_references) == 0, (
                "The following references point to the sky: {}".format(hanging_references)
            )

        obsolete_elements = merged_root.get_obsolete_elements(types_set.obsolete_elements)
        assert len(obsolete_elements) == 0, (
            "The following elements are marked as obsolete in schema version: {}".format(obsolete_elements)
        )

        removed_elements = merged_root.get_removed_elements(types_set.removed_elements)
        assert len(removed_elements) == 0, (
            "The following elements are marked as removed in schema version: {}".format(removed_elements)
        )

        string = merged_root.to_pretty_string().encode('utf-8')
        result = objectify.fromstring(string, self._get_parser())

        return result
