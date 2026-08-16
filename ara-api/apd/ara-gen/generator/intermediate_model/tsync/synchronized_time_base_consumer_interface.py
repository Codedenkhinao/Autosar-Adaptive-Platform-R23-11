"""
Synchronized Time base Consumer Interface class.
"""

from typing import List

class SynchronizedTimeBaseConsumerInterface(object):
    def __init__(self, fqn):
        self.fqn = fqn

    @property
    def name(self):
        return self.fqn.split("/")[-1]
