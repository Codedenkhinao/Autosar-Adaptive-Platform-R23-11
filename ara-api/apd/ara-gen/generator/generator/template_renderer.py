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
Generator
"""

import logging
import os
import sys

import inspect
import jinja2
import functools

class TemplateRenderer:

    def __init__(self, settings):
        self._settings = settings
        self._log = logging.getLogger(__name__)
        self._printed_files = []
        self._first_file = True

    @staticmethod
    def include_guard(namespaces_list, output_filename):
        result = "_".join(namespaces_list + [output_filename, ""])
        result = result.replace(".", "_")
        result = result.replace(":", "_")
        result = result.replace("-", "_")
        return result.upper()


    def write_output(self, template, output_dir, filename, **kwargs):
        """
        Writes the content of a template render to a file unless
        the command line options to only list files is set. Then it
        registers what file would have been written.
        """
        relative_file_path = os.path.join(output_dir, filename)
        output_dir_absolute = os.path.abspath(output_dir)
        full_path = os.path.abspath(relative_file_path)
        if self._settings.list_files:
            # No generation, just print filename (if requested)
            if full_path not in self._printed_files:
                self._printed_files.append(full_path)
                if self._first_file:
                    self._first_file = False
                    sys.stdout.write(full_path)
                else:
                    sys.stdout.write(';' + full_path)
        elif not os.path.isfile(full_path):
            if self._should_generate():
                # Actual generation enabled
                self._log.info("Generating %s", full_path)
                os.makedirs(output_dir_absolute, exist_ok=True)
                output = template.render(**kwargs)
                with open(full_path, 'w', encoding='utf-8') as f:
                    f.write(output)
        else:
            self._log.info("Not re-generating, because it already exists: %s", full_path)


    @staticmethod
    @functools.lru_cache(maxsize=64)
    def load_template(name, trim_blocks=True):
        generator_path = os.path.dirname(inspect.getfile(TemplateRenderer))
        template_folder = os.path.join(generator_path, "../templates")

        template_env = jinja2.Environment(
            loader=jinja2.FileSystemLoader(template_folder),
            trim_blocks=trim_blocks)

        return template_env.get_template(name)

    def _should_generate(self):
        return not self._settings.dry_run and not self._settings.list_files

