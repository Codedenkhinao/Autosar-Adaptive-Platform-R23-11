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
Entry point of aragen.
"""

import sys
import os
import signal
import logging

from generator.cli.aragen_args import AragenArgs
from generator.parser.lxml_preparser import LxmlPreparser
from generator.generator.generator import Generator
from generator.parser.default_parser import DefaultParser
from generator.parser.v49.parser_v49 import Parser_v49
from generator.parser.v50.parser_v50 import Parser_v50
from generator.parser.v51.parser_v51 import Parser_v51
from generator.parser.v52.parser_v52 import Parser_v52
from generator.parser.tree_helper import get_schema_from_tree
from generator.parser.exception_handling import handle_exceptions
from generator.generator.swpkg_generator import SoftWarePackage

def handle_sigint(signum, frame):
    """
    Handle SIGINT (i.e. Ctrl-c) properly.
    This entails triggering the system's default SIGINT handler
    after all our own processing has been done, so that a calling
    shell knows that we have terminated because of SIGINT.
    """
    # pylint: disable=unused-argument
    print('Interrupted by user', file=sys.stderr)
    signal.signal(signum, signal.SIG_DFL)
    os.kill(os.getpid(), signum)


def process_singletone_args(parser, args, log):
    done = False
    if args.list_machines:
        machines = parser.get_machines_fqn()
        log.info("machines in the input data: %s", machines)

        if machines:
            for machine in machines:
                print(machine)
        else:
            log.warning("No machines were found in the input data!")

        done = True

    if args.list_swps:
        software_packages = parser.get_sw_packages_fqn()
        log.info("Software Packages in the input data: %s", software_packages)

        if software_packages:
            for software_package in software_packages:
                print(software_package)
        else:
            log.warning("No Software Packages were found in the input data!")

        done = True

    if args.list_swcls:
        software_clusters = parser.get_sw_clusters_fqn()
        log.info("Software Clusters in the input data: %s", software_clusters)

        if software_clusters:
            for software_cluster in software_clusters:
                print(software_cluster)
        else:
            log.warning("No Software Clusters were found in the input data!")

        done = True

    if args.list_swc:
        software_components = parser.get_sw_components_fqn()
        log.info("Software Components in the input data: %s", software_components)

        if software_components:
            for software_component in software_components:
                print(software_component)
        else:
            log.warning("No Software Components were found in the input data!")

        done = True

    if args.list_processes:
        processes = parser.get_processes_fqn()
        log.info("processes in the input data: %s", processes)

        if processes:
            for process in processes:
                print(process)
        else:
            log.warning("No processes were found in the input data!")

        done = True

    if args.list_types:
        types = parser.get_types_fqn()
        log.info("types in the input data: %s", types)

        if types:
            for type in types:
                print(type)
        else:
            log.warning("No types were found in the input data!")

        done = True

    if done:
        exit(0)


@handle_exceptions(error_string_template="ERROR: {exception_text}")
def main(argv=None):
    """
    Main entry point to aragen.
    """
    signal.signal(signal.SIGINT, handle_sigint)

    if argv is None:
        argv = sys.argv

    args = AragenArgs(argv)

    # Configure root logger, from which all other logger inherit their settings.
    root_level = logging.WARNING - 10*args.verbose
    # The simple calculation above does not cope with the fact that our own TRACE level
    # does not fully adher to the level number sequence rule.
    if args.verbose >= 3:
        root_level = logging.TRACE
    log_format = '[{filename},{lineno}] [{levelname:<8}]: {message}'

    # Make sure that there is always at least one handler in the list,
    # otherwise logging.basicConfig() might add in some default handlers.
    log_handlers = [logging.NullHandler()]
    if not args.quiet:
        # This option only concerns itself with suppressing console output.
        log_handlers.append(logging.StreamHandler())
    if args.log:
        log_handlers.append(logging.FileHandler(args.log))
    logging.basicConfig(level=root_level, format=log_format, style='{', handlers=log_handlers)

    log = logging.getLogger(__name__)
    log.info('Starting up...')
    log.debug("Using input from %s", args.files)

    if ('SWPKG' in args.generate):
        log.info("Generate SWPKG skip parsing arxml")
        swpkg_gen = SoftWarePackage(args, log)
        swpkg_gen.generate()

    else:
        # Step 1: Parse Input Files.
        arxml_tree = LxmlPreparser().parse(args.files, args.no_reference_checking)

        # Step 2: Create Parser
        used_schema = get_schema_from_tree(arxml_tree)
        if used_schema == "AUTOSAR_00052.xsd":
            used_parser = Parser_v52(arxml_tree, args)
        elif used_schema == "AUTOSAR_00051.xsd":
            used_parser = Parser_v51(arxml_tree, args)
        elif used_schema == "AUTOSAR_00050.xsd":
            used_parser = Parser_v50(arxml_tree, args)
        elif used_schema == "AUTOSAR_00049.xsd":
            used_parser = Parser_v49(arxml_tree, args)
        else:
            used_parser = DefaultParser(arxml_tree, args)

        # Step 3: Process list-and-exit commands:
        # --list-machines,
        # --list-software-components,
        # --list-processes
        process_singletone_args(used_parser, args, log)

        # Step 4: Create Intermediate Model.
        intermediate_model = used_parser.create_intermediate_model()

        # Step 5: Generation.
        gen = Generator(args)
        gen.generate(intermediate_model)

    log.info('Finished.')
