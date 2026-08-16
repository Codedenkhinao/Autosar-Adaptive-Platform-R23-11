VPM implementation details
==========================

The following sequence diagram shows the simplified campaign execution.

\htmlonly
![Update campaign simplified](images/vpm_campaign_minimal.svg)
\endhtmlonly
\image latex vpm_campaign_minimal.pdf "Update campaign simplified" width=16cm

The next sequence shows the same campaign with all details.

\htmlonly
![Update campaign detailed](images/vpm_campaign_complete.svg)
\endhtmlonly
\image latex vpm_campaign_complete_part1.pdf "Update campaign detailed part 1" width=14cm
\image latex vpm_campaign_complete_part2.pdf "Update campaign detailed part 2" width=13cm

# Campaign History

The UCM Master can record the history of all the Update Campaigns that it has handled since its first start.
This campaign history is stored in the following file: var/lib/apd_ucm/UCM_MASTER_HISTORY.json.
Each history entry contains, among other information, the campaign resolution, all the applied actions and the UCM subordinates errors if any.
