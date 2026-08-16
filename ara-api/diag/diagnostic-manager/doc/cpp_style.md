# Installation (Eclipse)

The instructions are merely from: http://www.cppstyle.com/

- Install the plugin for Eclipse from  http://www.cppstyle.com/update (Add update-site)
- Also those could be used:
  * http://www.cppstyle.com/mars (Eclipse Mars)
  * http://www.cppstyle.com/luna (Eclipse Luna)
  * http://www.cppstyle.com/kepler (Eclipse Kepler)

Install clang-format via `sudo apt-get install clang-format`.

Setup Eclipse:

Go to: _Preferences -> C/C++ -> CppStyle_
* Formatter page: Switch "Code Formatter" from [built-in] to "CppStyle (clang-format)"
* CppStyle page:
  - enter path to clang-format (e.g. /usr/bin/clang-format)
  - enter path to cpplint.py (e.g. path/to/gitrepo/bin/cpplint.py)
  - tick "Enable cpplint"
  - optional: tick "Run clang-format on file save"

There is the need to have a `.clang-format` file in the source codes parent folder structure. The file is placed directly within the ara-api folder.

To create this file (if not existent), the following command could be used:

`clang-format -dump-config -style=Google > .clang-format`

To get an understanding of the settings, the following ressources are helpful:

http://clang.llvm.org/docs/ClangFormatStyleOptions.html
https://clangformat.com/

# Usage

With `STRG + SHIFT + F`, the formatter is being executed in Eclipse. Or on file save if checkbox has been enabled.

The formatter could also be executed for a whole directory (with subdirectories) with the following command:
```
find . -iname \*.h -o -iname \*.cpp | xargs clang-format -i
```

# Styleguide
Here are some hints for the developers, that the autoformatter may not consider:
-	For enumeration values we decided to stick to the constant variable naming scheme like kThisIsMyEnumValue because UDS provided their constants also in camel case so that searching for that constants is compatible to the code.

-	Missing usernames in TODO's. As we don't need that actually (who's going to look after?), we don’t use that. We should create userstory’s instead of sticking TODOs somewhere in the code.

-	Acronyms in functions, methods and Variables are not written in CAPITAL letters, but CamelCase. For example the classname for an UDS-Message should be written as UdsMessage.

-	Line-comments (//) should have 2 spaces in before and one space after (between slashes and actual comment)

-	One problem that also appears is the check for const references "Is this a non-const reference? If so, make const or use a pointer". At some places this could be fixed, but we also decided to prefer that way of passing references instead of pointers to avoid checking everywhere for nullptr.
