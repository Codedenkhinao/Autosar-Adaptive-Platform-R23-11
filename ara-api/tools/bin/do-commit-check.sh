#! /bin/bash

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


# This script checks some of the commit guidelines from 
# https://wiki.autosar.org/doku.php?id=personal:martinwillers:minimum_integration_checklist
# It has to be run from inside the git repo to be checked.
# It will check the current branch or a branchname provided as argument.

if ! git rev-parse --is-inside-work-tree > /dev/null 2>&1; then
    echo "Error: Script must be called from inside a git repo"
    exit 1
fi
if [ $# -ge 1 ]; then
    BRANCH=$1
else
    BRANCH=`git rev-parse --abbrev-ref HEAD`
fi
echo "Checking branch $BRANCH"
ISSUEKEY=`echo $BRANCH | awk '{ if (match($0, /(AR|TFAPD)-[[:digit:]]+/, arr) != 0) print arr[0] }'`

if [ -z ${ISSUEKEY} ]; then
    echo "Warning: No issue key found, checks disabled!"
fi

# The git-log command will return commits unique to the checked branch in reverse order
# 0-bytes are used to separate the commits
# The log output is piped into the awk script in the bottom of this file

git log $BRANCH --not master --reverse --format=format:%x00%h%n%B | awk -f <(sed -e '0,/^#!.*awk/d' $0) expectedIssueKey=$ISSUEKEY
exit $PIPESTATUS

#!/usr/bin/awk -f
BEGIN {
    # Define null-byte as record separator
    RS = "\x00"
    # Newlines as field separators
    FS = "\n"
}
{
    # Alias variables for hash and subject
    hash = $1
    subject = $2
    foundExpectedIssueKey = 0

    # Skip empty records
    if (NF == 0)
    {
        next
    }

    # Check subject length
    if (length(subject) > 50)
    {
        print hash, "Warning: Subject line exceeds 50 characters (" length(subject) "):", subject
    }
    # Check if an issue key is used in the subject
    match(subject, /(AR|TFAPD)-[[:digit:]]+/, arr)
    if (arr[0] != "")
    {
        print hash, "Warning: Found issue key", arr[0], "in subject, consider moving to body:", subject
    }    
    # Compare the current subject with previous ones
    for (key in subjArray)
    {
        if (subject == subjArray[key])
        {
            print hash, "Warning: Reused subject from", key
        }
    }

    # Check line following the subject
    if (length($3) != 0)
    {
        print hash, "Error: Line after subject line shall be empty!:", $3
    }

    # Check other body lines
    for(i = 4; i <= NF; i++)
    {
        if (length($i) > 72)
        {
            print hash, "Warning: Body line exceeds 72 characters (" length($i) "):", $i
        }
        if (match($i, expectedIssueKey) != 0)
        {
            foundExpectedIssueKey = 1
        }
    }

    # End of the commit message, we should have found the issue key by now
    if (foundExpectedIssueKey == 0)
    {
        print hash, "Error: This commit does not contain the expected issue key", expectedIssueKey
    }

    # Store the subject for uniqueness check on next item
    subjArray[hash] = subject
}
