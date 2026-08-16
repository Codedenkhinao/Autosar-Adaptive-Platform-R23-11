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
Component class.
"""

from generator.intermediate_model.platform_health_management.supervised_entity import SupervisedEntity
from generator.intermediate_model.platform_health_management.recovery_notification import RecoveryNotification
from generator.intermediate_model.platform_health_management.health_channel import HealthChannel
from ..utils.container import Container
from ..communication_management.service import Service
from ..persistency.kvs_interface import KvsInterface
from ..tsync.synchronized_time_base_consumer_interface import SynchronizedTimeBaseConsumerInterface
from ..tsync.synchronized_time_base_provider_interface import SynchronizedTimeBaseProviderInterface

from typing import List

class Component(object):
    """An Adaptive Component corresponds to one functional
    entity capable of communicating via ara::com"""
    def __init__(self, name, fqn=None):
        if name == "":
            raise AssertionError("A component must have a name")
        self._name = name
        self._required_services = Container()
        self._provided_services = Container()
        self._persistency_interfaces = Container()
        self._supervised_entity_interfaces = Container()
        self._health_channel_interfaces = Container()
        self._recovery_notification_interfaces = Container()
        self._sync_tb_provider_interfaces = Container()
        self._sync_tb_consumer_interfaces = Container()
        self.fqn = fqn

    def __str__(self):
        return "Component(%s)->Interfaces(%s)" % (self.name, self.services)

    def __repr__(self):
        return self.__str__()

    def add_required_service(self, service: Service):
        """Adds the service to the set of services in this component,
        the set is composed of all services required or provided
        by the component"""
        self._required_services.add(service)

    def add_provided_service(self, service: Service):
        """Adds the service to the set of services in this component,
        the set is composed of all services required or provided
        by the component"""
        self._provided_services.add(service)

    def add_persistency_interface(self, interface: KvsInterface):
        self._persistency_interfaces.add(interface)
    
    def add_supervised_entity_interface(self, supervised_entity_interface: SupervisedEntity):
        self._supervised_entity_interfaces.add(supervised_entity_interface)

    def add_health_channel_interface(self, health_channel_interface: HealthChannel):
        self._health_channel_interfaces.add(health_channel_interface)

    def add_recover_notification_interface(self, recovery_notification_interface: RecoveryNotification):
        self._recovery_notification_interfaces.add(recovery_notification_interface)
        
    def add_sync_tb_provider_interface(self, sync_tb_provider_interface: SynchronizedTimeBaseProviderInterface):
        self._sync_tb_provider_interfaces.add(sync_tb_provider_interface)
        
    def add_sync_tb_consumer_interface(self, sync_tb_consumer_interface: SynchronizedTimeBaseConsumerInterface):
        self._sync_tb_consumer_interfaces.add(sync_tb_consumer_interface)

    @property
    def name(self) -> str:
        """Get the name of the component"""
        return self._name

    @property
    def required_services(self) -> List[Service]:
        """Get the set of services belonging to this Component"""
        return self._required_services

    @property
    def provided_services(self) -> List[Service]:
        """Get the set of services belonging to this Component"""
        return self._provided_services

    @property
    def services(self) -> List[Service]:
        return self._provided_services + self._required_services

    @property
    def persistency_interfaces(self) -> List[KvsInterface]:
        return self._persistency_interfaces

    @property
    def supervised_entity_interfaces(self) -> List[SupervisedEntity]:
        return self._supervised_entity_interfaces

    @property
    def health_channel_interfaces(self) -> List[HealthChannel]:
        return self._health_channel_interfaces

    @property
    def recovery_notification_interfaces(self) -> List[RecoveryNotification]:
        return self._recovery_notification_interfaces
    
    @property
    def sync_tb_provider_interfaces(self) -> List[SynchronizedTimeBaseProviderInterface]:
        return self._sync_tb_provider_interfaces
    
    @property
    def sync_tb_consumer_interfaces(self) -> List[SynchronizedTimeBaseConsumerInterface]:
        return self._sync_tb_consumer_interfaces
