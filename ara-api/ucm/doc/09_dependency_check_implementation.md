# Software Cluster Dependency Check Implementation

This chapter details control flow of software cluster dependency check implementation in UCM Master and functions used in implementing dependency check.

## Functions used

* ValidateMissingDependency()
* MapProcessRef()
* MapTransferRef()
* Verification()
* ValidateDepends()
* ValidateConflicts()

## ValidateMissingDependency()

This method checks whether dependency(DEPENDS-ON, CONFLICTS-TO) are configured or not, if configured proceeds with validation of missing dependency.

## MapProcessRef()

This function collects process step references from vehicle package and pairs with corresponding ucm subordinate.

## MapTransferRef()

This function collects transfer step references from vehicle package and pairs with corresponding ucm subordinate.

## Verification()

This method fetches software cluster reference for particular software package and validates conflicts and dependencies of referred software clusters.

## ValidateDepends()

This method validates dependency of software clusters.

## ValidateConflicts()

This method validates conflicts of software clusters.

# Control flow

Below flowchart depicts control flow of Missing Dependency Check implementation.


\htmlonly
![Dependency Check](images/dependencyCheck.svg)
\endhtmlonly
\image latex dependencyCheck.pdf "Dependency Check" width=14cm
