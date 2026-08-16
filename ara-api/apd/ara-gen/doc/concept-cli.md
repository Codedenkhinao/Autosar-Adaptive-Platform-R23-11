## ARAGen ReMastered

### Usage
```
          aragen [FLAGS] [ARGUMENTS] FILES
```

The current list of supported FLAGS and ARGUMENTS can be obtained via ```aragen --help```

```
-------------------REQUIRED-----------------------
FILES                       A list of files that will be input for the generator, can be either globs,
                            individual files or a directory. In the case that there is a path to a
                            directory all .arxml files under the directory will be used as input
```

ARAGen is able to generate bindings to different networking libraries; currently supported libraries are:

| Binding     | Supported libs                                | Default |
| ----------- | --------------------------------------------- | ------- |
| **SOMEIP**  | vsomeip, [wrsomeip (under development)], none | vsomeip |
| **DDS**     | opendds, none                                 | none    |
| **USERDEF** | vsomeip (in local mode), none                 | none    |

### Example Use cases
1. **`aragen -o output cm_provider_subscriber_scenario/`**  
This command will generate the contents of the folder cm_provider_subscriber_scenario in a folder output under the current directory.  
Everything that can be generated will be generated, i. e. Service Interface headers, including proxies and skeletons, process-related manifests for Execution Management and machine-related configs for vsomeip daemon, networking and EM.  
SOMEIP network bindings will be generated if they are present in the system.  
 
1. **`aragen -o output --dds-libs=opendds cm_provider_subscriber_scenario/`**  
This command does the same as 1. with the difference that opendds bindings will be generated if DDS deployment info is found in the input ARXMLs.
 
1. **`aragen -o output --software-components=/apd/da/radarService cm_provider_subscriber_scenario/`**  
This command will generate only service interface headers (including proxies and skeletons), but e. g. no bindings for the radar/fusion example.  
The output will be placed in the output directory.  
The generation of only generic parts allows the handover of "contracts" 3rd party developers, even when the full model is not ready.

1. **`aragen -o output --processes /apd/da/fusion_instance1 cm_provider_subscriber_scenario/`**  
This command will generate process-related sources and manifests, that is, Execution manifests, network bindings (tied to library as described above).

1. **`aragen -o output --swcls /apd/da/fusionCoreCluster`**
This command will generate the SoftwareCluster Manifest for the SoftwareCluster under the given path.

1. **`aragen -o output --swps /apd/da/fusionSoftwarePackage`**
This command will generate the SoftwarePackage Manifest for the SoftwarePackage under the given path.
