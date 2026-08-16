# APD client-side git hooks

This directory contains client-side git hooks for APD development.

+ pre-commit

    A git pre-commit hook that checks whether the staged files of a commit contain any violations of our formatting guidelines (i.e., have not been formatted with clang-format).
    This is a client-side hook that has to be installed manually into your local repository clone:

    `$ cd /path/to/ara-api`
    `$ (cd .git/hooks && ln -s ../../tools/git-hooks/pre-commit)`

    This pre-commit hook supports partial staging (e.g. with "git add -p").
    It supports the same mechanism for providing an alternative filename of clang-format as described for the script `do-clang-format.sh`;
    if your system does not have clang-format under this name (e.g. it has "clang-format-4.0" instead), then you can pass that filename as environment variable to the hook:

    `$ export CLANG_FORMAT_CMD=clang-format-4.0`

    You should put this command into your .bashrc.
