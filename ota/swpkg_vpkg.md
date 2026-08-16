# Steps for SWPKF and VPKG generation and activation

## Ensure that you are running the commands as super user **(sudo su)**

**bash build_aa_ota.sh vir -ma1 -hello_app**

INSTALL:
> **bash aragen_swpkg.sh -pkg_ver 1.0.0 -pkg_action Install -func_group UpdatableApplicationFG hello_app**
>
>> *replace ucm_vpm_simple.arxml inside ota/input/vpkg with contents of Install_sample_ara_ucm.arxml*

UPDATE:
> **bash aragen_swpkg.sh -pkg_ver 2.0.0 -pkg_action Update -func_group UpdatableApplicationFG hello_app**
> > *replace ucm_vpm_simple.arxml inside ota/input/vpkg with contents of Update_sample_ara_ucm.arxml*

REMOVE:
> **bash aragen_swpkg.sh -pkg_ver 2.0.0 -pkg_action Remove -func_group UpdatableApplicationFG hello_app**
>
> > *replace ucm_vpm_simple.arxml inside ota/input/vpkg with contents of Remove_sample_ara_ucm.arxml*


**bash aragen_vpkg.sh hello_app**
**bash activate_swpkg_vpkg.sh -ma1 hello_app**