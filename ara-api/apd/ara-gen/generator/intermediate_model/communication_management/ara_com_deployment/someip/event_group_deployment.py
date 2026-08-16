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
Event-group deployment class.
"""

from ..deployment import Deployment
from ....utils.container import Container


class EventGroupDeployment(Deployment):
    """Describes deployment information necessary for an EventGroup"""
    def __init__(self, event_group_id):
        super().__init__()
        self._id = event_group_id
        self._events = Container()
        self._triggers = Container()

    @property
    def event_group_id(self) -> int:
        """Get event group deployment id"""
        return self._id

    @property
    def events(self) -> Container:
        """Get the events in the event group"""
        return self._events

    def add_event(self, event):
        """Add an Event to this EventGroup"""
        self._events.add(event)

    @property
    def triggers(self) -> Container:
        """Get the trigger in the EventGroup"""
        return self._triggers

    def add_trigger(self, trigger):
        """Add a Trigger to this EventGroup"""
        self._triggers.add(trigger)

