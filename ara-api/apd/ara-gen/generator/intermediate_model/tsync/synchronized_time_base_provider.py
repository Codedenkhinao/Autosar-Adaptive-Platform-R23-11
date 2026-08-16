"""
Synchronized Time base Provider class.
"""

from typing import List
from .time_base_resource import TimeBaseResource

class SynchronizedTimeBaseProvider(TimeBaseResource):
    def __init__(self, fqn, ar_model):
        super().__init__(fqn)
        self.__network_time_master = None

