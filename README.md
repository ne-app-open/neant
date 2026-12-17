<!-- ReadMe of the NeANT -->

# Ne.app NeANT 🏗️

<a href="LICENSE"><img src="https://img.shields.io/badge/LICENSE-Apache--2.0-blue.svg?style=for-the-badge" alt="LICENSE"></a>
![GitHub Repo Stars](https://img.shields.io/github/stars/ne-app-open/neant?style=for-the-badge)

> [!NOTE]
> Stable and Validation PDK installers have moved to the scripts/ folder! Please update
> your path accordingly.

## Getting Started

Please follow the instructions below in order to get started with NeANT:

## Building

You will need the following:

- `nebld`, Ne.app's in-house build system.
- `MinGW` or `Clang`, depending on the HAL/target ISA.
- `CoreUtils`, for the core compiler utilities.

### Installing

> [!NOTE]
> On Windows, you will need to use the setup link at:
> `curl -fsSL http://setup.nekernel.org`.

```sh
curl -fsSL http://install.nekernel.org | sh
```

## Testing

Host unit tests use GoogleTest (fetched by CMake) and need `nekrnl` checked out next to
this repository. They compile the real baseapi and CommonCore sources for the host and
link them against small fkrnl (fake kernel), so no kernel boot is needed.

```sh
cmake -S private/tests -B build/tests -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

Tests live in a `test/` folder next to each module's `src/`. They are kept out of `src/`
because nebld globs `src/*.cpp` into the shipped DLL.

## Tutorial

The primers and tutorials are available at:

- https://primer.src.nekernel.org
- https://primer.nectar.nekernel.org

They are designed to make onboarding easier for users and developers.

## Ne.app User Groups

Ne.app has a user group on our [Discord](https://discord.gg/uD76Qweght).

###### Copyright 2022-2026, Ne.app. Licensed under Apache 2.0.
