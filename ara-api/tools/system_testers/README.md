# System Test "Tester Programs"

## Summary 

This directory contains a part of the system test, which implements "System Tests of Adaptive Platform" (AUTOSAR_TR_AdaptivePlatformSystemTests.pdf) for the Adaptive Platform Demonstrator.

The system test implementation consists of two groups of software:

1. Test Applications, which are Adaptive Applications run on Adaptive Platform
2. Tester Programs, which run outside of Adaptive Platform, e.g. on PC, communicate with the Test Applications, trigger actions on and evaluate result/output from the applications.

This directory contains the "2. Tester Programs".
The "1. Test Applications" are in separate sample-applications repository under st_scenarios/test_suite.

## Notes 

- How content here differs from or relates to that of sample-applications/st_scenarios/test

    The system test implementation is currently migrating from old implementation (aka scenario2) to new implementation (aka scenario3).

    This directory (ara-api/tools/system_testers) contains tester programs for the new implementation and will be enhanced and maintained.

    The other directory (sample-applications/st_scenarios/test) contains tester programs for the old implementation. It will not longer be enhanced, will become empty as applications migrate to the new implementation, and will be removed.
