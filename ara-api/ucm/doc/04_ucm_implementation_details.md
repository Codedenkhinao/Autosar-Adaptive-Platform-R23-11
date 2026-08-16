UCM implementation details {#implementation_details}
====================================================

# Base technology for A/B switching {#nvm}

UCM implements A/B switching using version-tagged software cluster
directories inside the platform's filesystem and a common file which
lists the active software clusters processes in \ref processes_list.

UCM does currently not modify other Functional Clusters, nor system
components like kernel and base libraries.

## Filesystem layout {#filesystem_layout}

UCM installs each software cluster by shortname in a different directory.
Subdirectories are used for different versions so they can be installed
side by side to enable rollback. If `Finish()` is called the old/removed
version is removed from the filesystem or in case of previous rollback the
updated/installed version is removed.

To illustrate this a simple example is used. Consider a system which
has these software clusters installed:

| Software cluster shortname | Version |
|----------------------------|---------|
| swcl_parkassist            | 1.0.0-3 |
| swcl_camera                | 1.0.4-0 |

In the processing phase swcl_parkassist is updated, swcl_camera is
removed and swcl_radar is added because the parkassist now uses
a radar instead of a camera:

| Software cluster shortname | Version |
|----------------------------|---------|
| swcl_parkassist            | 1.0.0-4 |
| swcl_radar                 | 1.0.0-0 |

The following image shows the structure on the filesystem after activation
has been called.

\image latex apd_ucm.pdf "Directory structure for software clusters" width=12cm

The two versions of swcl_parkassist are installed side by side, swcl_camera
is still on the file system and swcl_radar has been extracted to the file
system. A new process list was created in `PROCESSES_ver43.json` and the link is switched
to the new version. Execution management could now be notified to use the updated
processes list to start newly installed processes and/or restart updated ones.

If the system does a rollback to the old state `PROCESSES.json` is linked back
to `PROCESSES_ver42.json`.

Upon finish the obsolete software cluster versions and the obsolete processes list
is removed again.

## Processes list {#processes_list}

The processes list contains all activated platform processes. In the example
use case it would look like this before the processing:

\htmlonly
![Process list before update](images/ucm_plist_1.svg)
\endhtmlonly
\image latex ucm_plist_1.pdf "Process list before update" width=16cm

The new file is created after Activate() is called. It contains updated paths
to the new version of swcl_parkassist, removed the entry for swcl_camera's
processes and a new entry for the newly installed swcl_radar.

\htmlonly
![Process list after update](images/ucm_plist_2.svg)
\endhtmlonly
\image latex ucm_plist_2.pdf "Process list after update" width=16cm

# Package format {#package_format}

The demonstrator implementation of Update And Configuration Management uses
a vendor-specific package format consisting of a Zip archive with
*defined order of elements* to enable processing in streaming mode.
The following image shows its internal structure and ordering.

\image latex SwPkgtreeview.pdf "UCM Software Package Content" width=11.7cm

Each Software Package addresses one Software Cluster.
For every process inside the software
package it contains subdirectories with the process executables
and their configuration or resource files.
Although processes might share the same binary as in the example, there
is currently no use of references for this in the packaging nor when
writing them to the filesystem (e.g. using hard-/ or softlinks).

The contents of the manifest files are explained in the following subsections.

## Authentication and integrity protection

Authentication and integrity protection of data is implemented by means of
public key cryptography. As modeled in the AUTOSAR_TPS_ManifestSpecification
two actors are involved here, the vendor and the packager. The vendor signs
the software cluster by adding cryptographically secure artifact checksums
using SHA-256 to the software cluster manifest. This manifest also contains
the vendor certificate which contains the vendor public key that is used to
verify the vendor signature (`SWPKG_MANIFEST.sig`).

In the same way the packager adds artifact checksums to the software package
manifest and signs it with its own key. The benefit of this approach is that
only one computationally expensive public key verification has to be done for
each manifest and the included files can be verified by a comparatively cheap
hashsum matching.

The following image shows a sequence chart of how and by whom signatures are
created. The checking process on the target is basically a reversal of these
operations.

\htmlonly
![Signature creation and verification process](images/signature.svg)
\endhtmlonly
\image latex signature.pdf "Signature creation and verification process" width=16cm

The certificates are currently self-signed as there is no public key
infrastructure (PKI) in place yet. The implementation uses the botan library
and Edd25519 based keys due to their smaller certificates and signatures.

## Software Package manifest {#software_package_manifest}

The software package manifest contains meta information about the software
cluster contained in a software package.
The current implementation uses a JSON representation of the ARXML definition in the
metamodel. Some attributes like compressedSoftwarePackageSize and
uncompressedSoftwarePackageSize are not contained in the manifest as they can
be determined from the size of the archive and its metadata.

The following figure shows the Software Package manifest
(`SWPKG_MANIFEST.json`) for an installation package.
Consistency information is embedded into the manifest in the
key `files` using SHA-256 hashes. The generation is supported
by tooling.

\htmlonly
![Software package manifest example](images/ucm_swp_json.svg)
\endhtmlonly
\image latex ucm_swp_json.pdf "Software package manifest example" width=16cm

The Software Cluster manifest for this package (`SWCL_MANIFEST.json`)
contains this information.

\htmlonly
![Software cluster manifest example](images/ucm_swcl_json.svg)
\endhtmlonly
\image latex ucm_swcl_json.pdf "Software cluster manifest example" width=16cm

Currently no delta packages are implemented, i.e. every package replaces
the existing software cluster during processing. For delta package type packages
the install steps shall be applied on the existing software cluster on
the NVM, i.e. they shall be merged.
