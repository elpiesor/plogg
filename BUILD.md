# How to Build plogg

## Overview

These instructions will get you a copy of plogg up and running on your local machine for development and testing purposes.
plogg is built and tested on Linux only, so there are no instructions for other systems.

Local builds can be faster because code can be optimized for current CPU instead of generic x86-64. Support for SSE4/AVX code paths
will be enabled if available on build machine.

## Getting the Source

This project is [hosted on GitHub](https://github.com/elpiesor/plogg). You can clone it using this command:

```
git clone https://github.com/elpiesor/plogg
```

## Dependencies

To build plogg:

- cmake 3.14 or later to generate build files (tested with 3.28)
- C++ compiler with C++17 support (tested with gcc 13)
- Qt 5 libraries (tested with Qt 5.15.2 and 5.15.13):
  - QtCore
  - QtGui
  - QtWidgets
  - QtConcurrent
  - QtNetwork
  - QtXml
  - QtLinguistTools
- git and network access during configuration, see below

To build the Vectorscan regular expressions backend (default):

- CPU with support for [SSSE3](https://en.wikipedia.org/wiki/SSSE3) instructions
- Boost (1.58 or later, header-only part)
- Ragel (6.8 or later)

To run the plugins (not needed to build plogg):

- Python 3.7 or later, available as `python3`. See [Python plugins](README.md#python-plugins).

Building tests:

- QtTest

All other dependencies are provided by [CPM](https://github.com/cpm-cmake/CPM.cmake) during cmake configuration stage (see 3rdparty directory).

CPM will try to find TBB, uchardet and xxhash installed on build host.
If a library can't be found, the one provided by CPM will be downloaded and built, so the first configuration needs network access.

## Building

### Configuration options

Options are passed to cmake as `-D<name>=<value>`. The options keep their klogg names.

| Option | Default | Meaning |
| ------ | ------- | ------- |
| `KLOGG_USE_VECTORSCAN` | `ON` | Use the Vectorscan regular expressions library. Needs SSSE3, Boost headers and Ragel. Pass `OFF` to build with the Qt regular expressions backend only |
| `KLOGG_USE_HYPERSCAN` | `OFF` | Use Hyperscan instead of Vectorscan |
| `KLOGG_BUILD_TESTS` | `ON` | Build the tests |
| `KLOGG_USE_LTO` | `ON` | Use link time optimization |
| `KLOGG_GENERIC_CPU` | `OFF` | Build for a generic CPU instead of the one of the build machine |

### Building on Linux

Here is how to build plogg on Debian or Ubuntu based systems.

Install dependencies:

```
sudo apt-get install build-essential cmake git pkg-config qtbase5-dev qttools5-dev libboost-all-dev ragel python3
```

Configure and build plogg:

```
cd <path_to_plogg_repository_clone>
mkdir build_root
cd build_root
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo ..
cmake --build . --parallel $(nproc)
```

If Qt is not installed system-wide, tell cmake where it is, for example `-DQt5_DIR=<path_to_qt>/lib/cmake/Qt5`.

Binaries are placed into `build_root/output`:

| File | Description |
| ---- | ----------- |
| `plogg` | The program |
| `plogg_portable` | The portable build, which keeps its settings next to the binary |
| `plogg_grep` | The console search tool |
| `klogg_tests`, `klogg_itests` | The tests |

The cmake targets keep their klogg names, so to build only the program use `cmake --build . --target klogg`.

Settings and plugins are still kept under the name klogg (`~/.config/klogg`).

## Building a package

On Debian and Ubuntu based systems cmake can make a `.deb` package. It needs the `file` utility. Build for a generic CPU,
so that the package runs on any x86-64 machine, and then run `cpack`:

```
sudo apt-get install file
cd <path_to_plogg_repository_clone>
mkdir build_root
cd build_root
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo -DKLOGG_GENERIC_CPU=ON ..
cmake --build . --parallel $(nproc)
cpack
```

The package is placed into `build_root/packages`. It installs the program as `plogg`, and the menu entry, icons and
documentation under the name plogg, so it can be installed next to klogg.

## Continuous integration

The workflow `.github/workflows/build.yml` is started by hand: open the **Actions** tab of the repository, choose **Build**
and click **Run workflow**. It builds plogg on Ubuntu 24.04, runs the tests and keeps the `.deb` package and a `tar.gz`
with the programs as artifacts of the run (30 days).

The workflow has two options:

- **version**, for example `24.11.1`. When it is empty the version is `24.11.0.<run number>`.
- **release**, which also publishes the packages as a GitHub release named `v<version>`. This needs a version. The tag
  is created on the commit that was built.

## Running tests

Tests are built by default. To turn them off pass `-DKLOGG_BUILD_TESTS=OFF` to cmake.
Tests use catch2 (bundled with the sources) and require Qt5Test module. Tests can be run using ctest tool provided by CMake:

```
cd <path_to_plogg_repository_clone>
cd build_root
ctest --build-config RelWithDebInfo --verbose
```

The test of the user interface can also be started directly, without a display:

```
build_root/output/klogg_itests -platform offscreen
```
