VPM design aspects
==================

This chapter details the design approach of the VPM implementation.

# Data flow

At the beginning of an update campaign, the VPM receives a Vehicle Package sent by the OTA-Client
and stores it into a specific folder (/var/lib/apd_ucm/swps/vpm/1.zip).

Later, upon RequestedPackage field update, OTA-Client will send the Software Packages of the
campaign to the VPM that will save them in the same place as the VehiclePackage.

Finally, the VPM will send these Software Packages to the different UCM Subordinates that will cache
them to process them subsequently.

# Control flow

The below sequence diagram is an overview of the control flow between the different modules involved in the
update campaign:

\image latex update_campaign.pdf "Update Campaign Control Flow" width=16cm

In brief, the OTA-Client will start the Update Campaign by sending a Vehicle Package to the VPM.
Then, VPM will parse it and based on the meta-information it will:

- 1) Request the right Software Packages to the OTA-Client
- 2) Creates the Campaign Steps

Once all Software Packages are received by the VPM, it will execute all the Campaign Steps previously created.
The different Campaign Steps are shown in the Class Overview below.

- VPM will execute the RolloutSteps sequentially
- VPM will execute the UcmSteps in parallel (1 thread per UCM subordinate)
- In every single UcmStep thread, all subsequent steps (SwpSteps & ActionSteps) are executed sequentially

 Once the campaign is terminated (i.e. all campaign steps have been executed by the VPM), the VPM and all the UCM
 subordinates involved shall be in the state kIdle.
 At that point, VPM will notify the OTA-Client by returning the transferExit() call of the latest Software Package
 that was transferred to the VPM.

# Class Overview {#class_overview_vpm}

The VPM implementation is following the modeling of the VehiclePackage of AUTOSAR_TPS_ManifestSpecification.

The VehiclePackageManager receives a VehiclePackage, parses it and generates
a structure of RolloutSteps. These contain several UcmStep which themselves
contain SwpSteps. The campaign is then processed according to this structure.

The VPM state machine is implemented by the class VpmStateMachine which is
based on the Boost StateChart Library.

A Subordinates class provides the VPM with a uniform access to all UCM subordinates involved in the campaign.

\image latex vpm_class_diagram.pdf "Vehicle Package Manager - class diagram" width=16cm
