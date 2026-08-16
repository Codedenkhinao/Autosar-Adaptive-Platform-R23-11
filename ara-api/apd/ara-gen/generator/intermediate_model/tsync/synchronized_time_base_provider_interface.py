"""
Synchronized Time base Provider Interface class.
"""

from typing import List

class SynchronizedTimeBaseProviderInterface(object):
    def __init__(self, fqn, time_base_kind):
        self.fqn = fqn
        self._time_base_kind = time_base_kind

    @property
    def name(self):
        return self.fqn.split("/")[-1]
