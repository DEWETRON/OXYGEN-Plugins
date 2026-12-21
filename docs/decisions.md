# Repository decisions

Each entry gives the decision, the reason, and what would make us revisit it. Add new entries at
the end; mark replaced ones as superseded.

## R1: Public repository

- **Why:** unrestricted CI on standard runners, issue tracking and releases.
- **Consequence:** only publishable content. Confidential customer work needs another place.

## R2: The ODK is a git submodule

- **Why:** one pinned version for all plugins, and its headers and docs are in the tree before
  the first build, where people and agents can read them.
- **Consequence:** needs `git submodule update --init`; ZIP downloads are incomplete.
- **Revisit when:** the submodule causes more trouble than it saves.

## R3: One top-level build, self-contained plugins

- **Why:** one set of commands; the ODK compiles once per build directory.
- **Consequence:** an ODK upgrade affects all plugins at once.

## R4: Plugins may use a custom ChannelDetails page

- **What:** the channel property `ODK/ChannelDetailsPage` names a QML item.
- **Risk:** the public ODK docs do not describe it yet. A later Oxygen version could change it.
- **Revisit when:** the ODK docs describe it (then link them), or Oxygen changes it.

## R5: Visual Studio Code is the standard editor

- **What:** instructions and project settings target VS Code on Windows and Linux. Visual
  Studio 2022 is the second option.
- **Why:** it is free, and coding agents integrate well with it.
- **Consequence:** the build is defined by CMake presets, not by editor project files. Windows
  still builds with the MSVC 2022 compiler.

## R6: Merging needs CI, not an approval

- **What:** `main` needs a pull request and passing CI. No approval is required. Force pushes
  and deletion are blocked. This applies to admins too.
- **Why:** often only one person works on a change and nobody is available to review it.
- **Consequence:** anyone with write access can merge their own change without a second person
  looking at it. CI does not recognise confidential content, so check it before pushing.
- **Revisit when:** there are enough maintainers to review each other.

## R7: Unit tests use a small own header, not Boost.Test

- **What:** tests include `cmake/mini_test.h` (`TEST_CASE`, `CHECK`, `CHECK_EQUAL`, `CHECK_LT`,
  `CHECK_GT`). No external test framework is needed.
- **Why:** the tests used five Boost.Test macros, while Boost needs a large download on Windows.
- **Consequence:** no test discovery, fixtures or floating-point tolerance checks. Add them to
  the header when a plugin needs them, or revisit this decision.
- **Revisit when:** tests need more than the header offers.
