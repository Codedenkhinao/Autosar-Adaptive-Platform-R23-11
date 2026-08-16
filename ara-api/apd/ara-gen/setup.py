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
Setup script for aragen.
"""

from setuptools import setup
from setuptools import find_packages

setup(
    name='aragen',
    version='0.1.0',
    packages=find_packages(
        exclude=(
            '*.test',
            '*.test.*',
            'test.*',
            'test'
        )),
    package_data={
        "generator.templates": ["*.j2"],
        "generator.templates.opendds_binding": ["*.j2"],
        "generator.templates.utils": ["*.j2"],
        "generator.templates.vsomeip_binding": ["*.j2"],
        "generator.templates.wrsomeip_binding": ["*.j2"],
        "generator.parser.schema": ["*.xsd"],
    },
    install_requires=[
        'MarkupSafe==2.0.1',
        'Jinja2==2.11.3',
        'lxml==4.5.2',
    ],
    python_requires=">=3.8",
    entry_points={'console_scripts': ['aragen=generator.cli.main:main']},
    url='https://www.autosar.org/',
    license='AUTOSAR',
    author='AUTOSAR',
    author_email='request@autosar.org',
    description='Adaptive AUTOSAR Code and Configuration Generator'
)
