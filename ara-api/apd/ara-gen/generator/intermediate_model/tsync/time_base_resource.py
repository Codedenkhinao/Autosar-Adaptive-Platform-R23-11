"""
Time Base Resource class.
"""

from typing import List

class TimeBaseResource(object):
    def __init__(self, fqn):
        self.fqn = fqn

    @property
    def name(self):
        return self.fqn.split("/")[-1]
