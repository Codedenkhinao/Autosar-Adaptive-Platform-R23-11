### Runtime manifests and scope of their generation

As per AUTOSAR_TPS_ManifestSpecification.pdf, the following runtime manifests may be used by Functional Clusters and expected to be present on running platform:

1. Execution Manifest [per Process entity]
1. Service Instance Manifest [per Process entity]
1. Machine Manifest [per Machine entity]


### Runtime Manifests layout and placement.

Although it is not mandated by standard how above mentioned manifests should be represented at the level of underlying operational system, the decision was made to provide them as:

1. JSON-formatted files in target's filesystem
1. Each manifest shall be represented as single file, each FC can read own section of the file as well as other sections if required.
1. Runtime Manifests assumed to be read-only entities provided by integrator at the time of system deployment.
1. Manifests update and replacement assumed to be done the same way as corresponding binaries update and management, either of one-time install or via UCM.
1. At the filesystem level, it is assumed that per-process entities [EM and SI Manifests] are placed in a etc subdirectory of application's directory.
    1. EM manifest shall be named `MANIFEST.json`
    1. SI manifest shall be named `SI_MANIFEST.json`
1. Per-Machine manifests are to be placed under `/etc/system/`
    1. Machine Manifest shall be named `machine_manifest.json`



