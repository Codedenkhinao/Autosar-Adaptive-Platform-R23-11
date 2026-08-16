Overview on architecture {#overview_on_architecture}
====================================================

# Design approach / Design principles {#design_approach}

The design goal of the Time Synchronization API for Adaptive AUTOSAR applications is to provide type-safe abstraction of time values in a std::chrono like manner. The end users shall be able to use arithmetic functions and converters provided by std::chrono with their own clocks. Since std::chrono is almost completely based on static members and compile time evaluation, the time sync API shall provide similar behaviour. This also aids the reduction of latency by shifting operations from runtime to compile time.

The goal of the Ethernet Time Synchronization Provider module (ara_tsync_daemon) is to provide autonomous tranmission of Timesync messages on the bus and work independently from the Time Master and Slave applications in the different Adaptive machines. Hence, the module does not provide public APIs for Adaptive AUTOSAR applications. It interacts with the Time Master and Slave applications in the respective Adaptive machines via ara::tsync's shared memory interface. The current implementation of the Ethernet Time Synchronization Provider uses the gPTP protocol (L2 Ethernet to be specific) and is therefore based on the AUTOSAR_PRS_TimeSyncProtocol and IEEE_802.1AS-2011_TSync_Protocol specifications.

# Overview on architecture {#arch_overview}

The ara::tsync public API consists of the following modules:
- ClockData classes (abstraction layers for time information stored in the system in a shared location. POD --> strong types)
- Internal helper classes to provide access to shared memory. 
- TimeBase classes (the clock type specific abstraction of time information)
- SynchronizedTimeBaseStatus class (container that is able to create and store snapshots of a clocks time info)

The Ethernet Time Synchronization Provider (ara_tsync_daemon) private API consists of the following modules:
- Clock class (abstracts the interaction with the Time provider and consumer)
- Message classes (provides functions for serialization and de-serialization of the gPTP messages)
- RawSocket class (provides functions for configuring, transmitting and receiving raw socket messages with SW/HW timestamps from the device driver)
- PTP class (abstracts the interaction with the Clock, Message, RawSockets objects and provides functions for gPTP communication, Slave clock offset calculation and correction)
- Util functions for converting time from timespec to std::chrono::nanoseconds (and vice versa) and converting message data from Network byte order to Host (and vice versa)
- PtpConfig struct (a universal container for PTP configurations)

# ara::tsync Class Overview {#ara_tsync_class_overview}

## RawClockData
A class that is used to read and write clock data from or to shared memory or any other shared location.

## ClockData
The ClockData class is used to provide specific abstraction of clock data stored somewhere in the system. PODs are translated into clock specific time_points and strongly typed enums.

## SpecifierMapping
The SpecifierMapping class is used to map a certain Instance specifier to a specific location in shared memory.

## TimeBaseType
The TimeBaseType enum is used to distinguish between different types of time bases.

## SynchronizedTimeBaseProvider
A SynchronizedTimeBaseProvider is used to publish local time information to other entities in the system. A SynchronizedTimeBaseProvider is using a reference clock to maintain its time. The "tick count" per reference clock quantum can be adjusted by setting the rate correction to value between ] 0.0 , INF [.

## SynchronizedTimeBaseConsumer
A SynchronizedTimeBaseConsumer is the local representation of a foreign clock. 

## SynchronizedTimeBaseStatus
The SynchronizedTimeBaseStatus class represents a snapshot of a time point including its states. It is used to provide Time Consumers access to the current time together with additional information about creation time and the Time Base's synchronization status.

## TimeBase
The TimeBase struct is defined in header file `timestamp.h` and represents a pseudo-clock.

# Ethernet Time Synchronization Provider Class Overview {#ptp_class_overview}

## Clock
The Clock class abstracts the interaction with the Synchronized Master clock (SynchronizedTimeBaseProvider) and Synchronized Slave clock (SynchronizedTimeBaseConsumer). It provides functions for initialization of the communication with the Time Master and Time Slave applications in APD via ara::tsync's shared memory interface, conversion from the device driver's clock (used for egress/ingress timestamps) to the Synchronized Master/Slave clock and synchronization of the Time Master/Slave's clock based on the offset computed by the Time information received on the bus.

## Message
This class is a parent class from which the different gPTP message types such as SYNC, FOLLOW_UP, etc. are derived. The class provides functions for serialization and de-serialization of the L2 Ethernet gPTP messages.

## SyncMessage
This class inherits the Message class and sets SYNC Message specific fields in the parent class' data array.

## FollowUpMessage
This class inherits the Message class and sets/reads FOLLOW_UP Message specific fields in the parent class' data array.

## RawSocket 
The gPTP protocol's Time synchronization accuracy depends on the accuracy of the timestamp that is taken when the messages are transmitted or received which means a timestamp from the application layer would not suffice. So, the message need to be timestamped with the help of the the device driver. The RawSocket class provides functions for doing this, i.e. configuration and storage of the egress/ingress timestamps from the device driver.

## PTP
The PTP object is a universal object that abstracts the interaction with the Clock, Message, RawSocket objects and facilitates gPTP communication on the bus. The class provides functions for tranmission/reception of the gPTP messages, computation of the Slave clock's offset to that of the Global Time Master, recording of Time Measurement data before synchronizing the local clock with Global Time and correction of the Time Slave's clock based on the offset computed from the Global Time received on the bus.

## PtpConfig
The PtpConfig struct serves as a universal configuration container. It provides configurations such as the network interface to use for communication, the interval between consecutive SYNC messages, the static propagation delay to use when computing the Slave clock's offset, the message format to use (current implementation supports only IEEE format), the timestamping mode (SW or HW) and so on.
