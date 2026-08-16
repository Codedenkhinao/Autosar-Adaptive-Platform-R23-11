# APD development helper tools

This directory contains helper tools for APD development.

+ do-clang-format.sh [dir]

    A script for formatting all C++ source code within a specified directory (or "." by default) with clang-format.
    Typical usage is to run it on your FC directory before committing, e.g.:

    `$ do-clang-format.sh per/`

    If your system does not have clang-format under this name (e.g. it has "clang-format-4.0" instead), then you can pass that filename as environment variable to the script:

    `$ CLANG_FORMAT_CMD=clang-format-4.0 do-clang-format.sh per/`

+ do-xmllint.sh [dir|file]

    A script for formatting all ARXML files within a specified directory (or "." by default) with xsltproc.
    Typical usage is to run it on your FC directory before committing, e.g.:

    `$ do-xmllint.sh diag/`

    But you can also run it on a single ARXML file, e.g.:

    `$ do-xmllint.sh apd/arxmls/shared_types.arxml`

+ do-jsonformat.sh [dir|file]

    A script for formatting all JSON files within a specified directory (or "." by default) with jq.
    Typical usage is to run it on your FC directory before committing, e.g.:

    `$ do-jsonformat.sh per/`

    But you can also run it on a single JSON file, e.g.:

    `$ do-jsonformat.sh apd/wrsomeip/cfg/wrsomeip_event.json`

+ do-commit-check.sh [branch]

    A script checking the commits to the selected (or currently checked out)
    branch for deviations from [minimum integrator checklist](https://wiki.autosar.org/doku.php?id=personal:martinwillers:minimum_integration_checklist).

    `$ do-commit-check.sh feature/TFAPD-3280-Automate-check-list-for-integrators`

    The script will extract AR- and TFAPD- issue keys from the parameter and
    use it in the checks. If no parameter is given the currently checked out
    branch is used. The working directory has to be inside the git repository
    containing the branch to be checked.

    Checked items are:
    1. Subject line length <50 chars
    2. Empty line after subject line
    3. Body line length <72 chars
    4. Unique subject lines for each commit
    5. Issue key present in each commit

+ update-code-uptraces.sh <spec fingerprints file> <source files>

    Update all @uptrace statements in the given files with the current fingerprints.
    Typical usage:

    `$ update-code-uptraces.sh /mnt/spec_item_fingerprints.json $(find core/ -name "*.h")

    This script performs blind updating of all @uptrace statements. You need may need to manually
    restore the fingerprints again that should actually not be updated.
    Alternatively, you could remove those spec item IDs from the <spec fingerprints file> before
    running this script.

+ analyze-uptraces.sh <csv file> <spec fingerprints file> <fc>

    A script for extracing, in a readable way, all uptraces that are marked as 'invalid' from the reporting file
    https://svn.autosar.org/repos/work/26_Standards/01_Sources/ZGEN_ToolReports/trace_analysis/code_uptrace_validation.csv,
    as well as determining which spec items from that file are not being uptraced to.

    Usage example:

    `$ show-invalid-uptraces.sh /mnt/code_uptrace_validation.csv /mnt/spec_item_fingerprints.json per`
