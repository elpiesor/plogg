# plogg

![media_small](https://user-images.githubusercontent.com/1620716/119145300-2d98b800-ba52-11eb-8d87-abe72cf65dd1.png)

[![GitHub license](https://img.shields.io/github/license/variar/klogg.svg?style=flat)](https://github.com/variar/klogg/blob/master/COPYING)
[![C++](https://img.shields.io/github/languages/top/variar/klogg?style=flat)]()
[![GitHub contributors](https://img.shields.io/github/contributors/variar/klogg.svg?style=flat)](https://github.com/variar/klogg/graphs/contributors/)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg?style=flat)](http://makeapullrequest.com)
[![Codacy Badge](https://api.codacy.com/project/badge/Grade/f6db6ef0be3a4a5abff94111a5291c45)](https://www.codacy.com/manual/variar/klogg?utm_source=github.com&amp;utm_medium=referral&amp;utm_content=variar/klogg&amp;utm_campaign=Badge_Grade)


[![Github all releases](https://img.shields.io/github/downloads/variar/klogg/total?style=flat)](https://github.com/variar/klogg/releases/)
[ ![Github](https://img.shields.io/github/v/release/variar/klogg?style=flat&label=Stable%20release&)](https://github.com/variar/klogg/releases/latest)

[![Packaging status](https://repology.org/badge/vertical-allrepos/klogg.svg)](https://repology.org/project/klogg/versions)

> **plogg is a fork of [klogg](https://github.com/variar/klogg) with a Python plugin system.**
> The program keeps the name klogg on disk: the executable is `klogg` and its settings live in `~/.config/klogg`.
> It has been built and tested on Linux only. See [Python plugins](#python-plugins).

Development status

[![Next milestone](https://img.shields.io/github/milestones/progress-percent/variar/klogg/4?style=flat&)](https://github.com/variar/klogg/milestone/4)
[![Ready for testing](https://img.shields.io/github/issues-raw/variar/klogg/status:%20ready%20for%20testing?color=green&label=issues%20ready%20for%20testing&style=flat)](https://github.com/variar/klogg/issues?q=is%3Aopen+is%3Aissue+label%3A%22status%3A+ready+for+testing%22)
[![Need documentation](https://img.shields.io/github/issues-search/variar/klogg?color=yellow&label=features%20need%20documentation&query=is%3Aissue%20label%3A%22status%3A%20need%20documentation%22&style=flat)](https://github.com/variar/klogg/issues?q=is%3Aissue+label%3A%22status%3A+need+documentation%22)
[![GitHub commits](https://img.shields.io/github/commits-since/variar/klogg/v22.06.svg?style=flat)](https://github.com/variar/klogg/commits/)
[![CI Build and Release](https://github.com/variar/klogg/actions/workflows/ci-build.yml/badge.svg)](https://github.com/variar/klogg/actions/workflows/ci-build.yml)

[![Chat on Discord](https://img.shields.io/discord/838452586944266260?label=Discord&style=flat)](https://discord.gg/DruNyQftzB) [![Join the chat at https://gitter.im/klogg_log_viewer/community](https://badges.gitter.im/klogg_log_viewer/community.svg)](https://gitter.im/klogg_log_viewer/community?utm_source=badge&utm_medium=badge&utm_campaign=pr-badge&utm_content=badge)

## Overview

plogg is a fork of klogg, a GUI application that helps browse and search
through long and complex log files. It is designed with programmers and
system administrators in mind and can be seen as a graphical, interactive
combination of grep, less, and tail.

![Klogg main window](docs/screenshots/main-window.png)

Please refer to the
[documentation](DOCUMENTATION.md)
page for how to use plogg.

I try to keep a [changelog](CHANGELOG.md) with monthly changes. 

## Table of Contents

1. [About the Project](#about-the-project)
1. [Python plugins](#python-plugins)
1. [Installation](#installation)
1. [Building](#building)
1. [How to Get Help](#how-to-get-help)
1. [Contributing](#contributing)
1. [License](#license)
1. [Authors](#authors)

## About the Project

Klogg started as a fork of [glogg](https://github.com/nickbnf/glogg) - the fast, smart log explorer in 2016.

Since then it has evolved from fixing small annoying bugs to rewriting core components to
make it faster and smarter that predecessor.

Development of klogg is driven by features my colleagues and I need
to stay productive as well as feature requests from users on Github and in glogg mailing list.

Latest news about klogg development can be found at https://klogg.filimonov.dev.

### About plogg

plogg is a fork of klogg 24.11, taken from upstream commit `25c7de6d` of 26 November 2024.
Changes made in klogg after that commit are not included.

The idea behind plogg is that the program should not have to grow with every new feature.
Instead it offers a general API for scripts, and features such as searching a folder or showing a
binary file are plugins written on top of it. Nothing in the program is specific to one plugin.

What has changed compared with klogg:

* **A plugin system.** Python scripts run as one-shot or long-running plugins. They can convert a file
  for the main view, search it in their own way, or fetch a file from elsewhere. Their output is shown in
  a results pane that links back to the source lines. A plugin can also send commands to the main window,
  such as opening a file at a line (`src/ui/src/pythonplugin.cpp`, `src/ui/include/pluginrows.h`).
* **Ten bundled plugins** in `plugins/`, including Search in directory, Hex view and JSON Viewer.
* **New features:** Edit → Edit line…, Edit → Go to offset, opening a search result in the next tab,
  and searching with no file open.
* **Safety switches:** `--no-plugins`, the **Enable plugins** setting and the `DISABLED` marker.
* **Documentation and tests:** new sections in [DOCUMENTATION.md](DOCUMENTATION.md) (Python plugins, Plugin API,
  Turning plugins off) and automated tests for the crawler widget and the main window.

The change is mostly new code. About 4,900 lines were added: roughly 2,000 in the UI, 800 in the plugins,
1,400 in the tests and 500 in the documentation. Only 86 lines of existing klogg code were changed or removed,
which keeps plogg close to upstream. The full list is in the commit history
(`git log 25c7de6d..`).

### Comparing with glogg

Klogg has all best features of glogg:

* Runs on Unix-like systems thanks to Qt5
* Is fast and reads the file directly from disk, without loading it into memory
* Can operate on huge text files (10+ Gb is not a problem)
* Search results are displayed separately from original file
* Supports Perl-compatible regular expressions
* Colorizes the log and search results
* Displays a context view of where in the log the lines of interest are
* Watches for file changes on disk and reloads it (kind of like tail)
* Is open source, released under the GPL

And on top of that klogg:

* Is heavily optimized using multi-threading and SIMD
* Supports files with more than 2147483647 lines
* Includes much faster regular expressions search (2-4 times)
* Allows combining regular expressions with boolean operators (AND, OR, NOT)
* Supports many common text encodings
* Detects file encoding automatically using [uchardet](https://www.freedesktop.org/wiki/Software/uchardet/) library (supports utf8, utf16, cp1251 and more) 
* Can limit search operations to some part of huge file
* Allows to configure several highlighters sets and switch between them
* Has a list of configurable predefined regular expression patterns
* Includes a dark mode
* Has configurable shortcuts
* Has a scratchpad window for taking notes and doing basic data transformations
* Provides lots of small features that make life easier (closing tabs, copying file paths, favorite files menu, etc.)

Here is a small demo showing how much faster klogg is (searching in ~1Gb file stored on tmpfs):

https://user-images.githubusercontent.com/1620716/117588567-bea39100-b12c-11eb-990a-90a667bcaeaa.mp4

List of glogg issues that have been fixed/implemented in klogg can be found [here](https://github.com/variar/klogg/discussions/302).

List of all changes can be found [here](https://github.com/variar/klogg/milestone/8?closed=1).

### Comparing with klogg

plogg is based on klogg 24.11 and keeps everything in it: the fast multi-threaded search, boolean
regular expressions, encoding detection, highlighters, dark mode, the scratchpad and the rest of the
list above.

And on top of that plogg:

* Has a Python plugin system with a general API, so new features can be written as scripts
* Includes ten plugins: search in a directory, hex view, JSON viewer, and several filters
* Lets a plugin send commands to the main window: open a file at a line, select a line or run a search
* Opens a result of a directory search in a new tab next to the current one, with the line selected
* Can search without any file open, for plugins that do not need one
* Shows binary files as a hex dump and can edit their bytes
* Can edit a line of the source file and jump to a byte offset
* Can turn the plugins off completely or one by one

And what it does not have:

* Installers, packages or testing builds. Build it from source
* Testing outside Linux. It has been built and tested on Linux only

**[Back to top](#table-of-contents)**

## Python plugins

plogg adds a plugin system. A plugin is a single Python 3 script that plogg runs for you.
It can convert a file for the main view, search it in its own way, or fetch a file from somewhere
else. plogg itself knows nothing about any single plugin: what a plugin needs is declared in
its script and exchanged as short JSON messages, so anyone can write one without touching the C++ code.
Plugins can also send commands back to the main window, for example to open a file at a given line.

![Plugins menu](docs/screenshots/plugins-menu.png)

### Bundled plugins

| Plugin | What it does |
| --- | --- |
| **Search in directory** | Searches a folder and all its subfolders for a phrase, like `grep -rin`. Results look like `path:line:text`. Double-click a result to open the file in the next tab with the line selected. It also works in a klogg with no file open. |
| **Hex view** | Shows a binary file as offsets, hex bytes and ASCII. Search for text, for bytes such as `DE AD BE EF`, or for a range such as `@0x100:256`. Bytes can be edited after a confirmation. |
| **JSON Viewer** | Formats a JSON document and finds references (`ref:42`, `path:/items/0`). **JSON Explorer** (needs Tkinter) opens an explorer window for the document. |
| **grep -C2** | Shows each match with two lines of context, linked to the source lines. |
| **All words** | Finds lines that contain all the given words, in any order. |
| **Word sequence** | Finds ordered sequences of terms and shows all lines in between. |
| **Fold repeats** | Groups consecutive identical lines that contain a string and shows how many there are. |
| **JSON field** | Extracts a field such as `http.status` from JSON log lines. |
| **Regex extract** | Lists the matches of a regular expression, or its first capture group. |
| **Open via SSH** | Opens `ssh://user@host/path` as a local snapshot. A line can be edited back on the remote host after a confirmation. |

Two features that go with them are **Edit → Edit line…** and **Edit → Go to offset**.

![Search in directory](docs/screenshots/search-in-directory.png)

A double-click on a result opens that file in a new tab next to the current one and selects the line.
If the file is already open, plogg only switches to its tab.

![The file opened at the line](docs/screenshots/open-at-line.png)

![Hex view](docs/screenshots/hex-view.png)

### Writing a plugin

Save a script in `~/.config/klogg/plugins/` and it appears in the **Plugins** menu. The script describes
itself with plain declarations at the top. This one lists the lines that contain a text, linked to the original log:

```python
import sys

PLUGIN_TYPE = "filter"
PLUGIN_NAME = "Literal matches"

pattern = sys.argv[1]
for number, line in enumerate(sys.stdin, 1):
    if pattern in line:
        print(f"{number}:{line}", end="")
```

Longer-running plugins can keep a Python process alive for a tab and talk to plogg in JSON lines:
they can ask it to open a file at a line, select a line or run a search. See the
[plugin API](DOCUMENTATION.md#plugin-api) for all declarations, the protocol and more examples.

### Turning plugins off

If a plugin ever gets in the way, for example it makes the program misbehave when it starts:

* run `klogg --no-plugins` to turn the whole plugin system off for that run,
* or clear **Enable plugins** in **Settings → General** (`plugins.enabled=false` in `klogg.conf`),
* or put the word `DISABLED` at the very start of one plugin file to ignore just that plugin.

See [Turning plugins off](DOCUMENTATION.md#turning-plugins-off) for the details.

### Requirements

Plugins need Python 3.7 or later available as `python3`. A few plugins also need other programs:
Tkinter for JSON Explorer, `grep` for **grep -C2** and the OpenSSH client for **Open via SSH**.
The plugin system has been built and tested on Linux only (Linux Mint 22, Qt 5.15, Python 3.12).
See [Requirements and platform support](DOCUMENTATION.md#requirements-and-platform-support).

**[Back to top](#table-of-contents)**

## Installation

This project uses [Calendar Versioning](https://calver.org/). For a list of available versions, see the [repository tag list](https://github.com/variar/klogg/tags).

### Current stable release builds

The packages below are built from upstream klogg and do **not** include the plugin system.
To use the plugins, build plogg from source (see [Building](#building)).

Upstream binaries can be downloaded from GitHub releases.

[ ![Release](https://img.shields.io/github/v/release/variar/klogg?style=flat)](https://github.com/variar/klogg/releases/latest)

#### Linux
It is recommended to use klogg package from distribution-specific [repositories](https://repology.org/project/klogg/versions).

Generic packages are available from klogg DEB and RPM repositories hosted at GitHub Pages.
They are built to run on Ubuntu 18.04/20.04/22.04 and Oracle Linux 7/8 (x86-64 only).

For DEB packages first download the gpg key:
```
curl -sS https://klogg.filimonov.dev/klogg.gpg.key | gpg --dearmor | sudo tee /etc/apt/keyrings/klogg.gpg
```

You might need to manually create `/etc/apt/keyrings` directory.

Then download the repository list file for you distribution (replace `<ubuntu_release>` with one of `bionic`, `focal`, `jammy`):
```
curl -sS https://klogg.filimonov.dev/deb/klogg.<ubuntu_release>.list | sudo tee /etc/apt/sources.list.d/klogg.list
```

Finally, install using apt
```
sudo apt-get update
sudo apt install klogg
```

If there is already an entry for JFrogg hosted klogg repository in `/etc/apt/sources.list`, then remove this line from it:
```
deb [trusted=yes] https://favpackage.jfrog.io/artifactory/klogg_deb/ <ubuntu_release> utils
```

For RPM download klogg repo file (replace `<oracle_release>` with one of `7`, `8`):
```
curl -sS https://klogg.filimonov.dev/rpm/klogg-oracle-<oracle_release>.repo | sudo tee /etc/yum.repos.d/klogg-rpm.repo
```

Then install using yum
```
sudo yum update
sudo yum install klogg
```

There is also an AppImage package that can be used without installation. To run klogg from AppImage, download the package and make in executable with either a file manager or terminal command `chmod +x <path_to_klogg_AppImage>` and then run the AppImage file.

AppImage uses FUSE2 and Ubuntu 22.04 has moved away from FUSE2 into FUSE3 and therefore you need to install the necessary package to enable compatibility with FUSE2 `sudo apt install libfuse2`.

As indicated by this link from the official appimage documentation: https://docs.appimage.org/user-guide/troubleshooting/fuse.html#setting-up-fuse-2-x-alongside-of-fuse-3-x-on-recent-ubuntu-22-04-debian-and-their-derivatives

**[Back to top](#table-of-contents)**

## Building

Please review
[BUILD.md](BUILD.md)
for how to setup plogg on your local machine for development and testing purposes.
The build targets and the executable are still called klogg.
Running the plugins needs Python 3.7 or later, see [Python plugins](#python-plugins).

## How to Get Help

First, please refer to the
[documentation](DOCUMENTATION.md)
page.

You can open issues using [klogg issues page](https://github.com/variar/klogg/issues)
or post questions to glogg development [mailing list](http://groups.google.co.uk/group/glogg-devel).

## Contributing

We encourage public contributions! Please review [CONTRIBUTING.md](CONTRIBUTING.md) for details on our code of conduct and development process.

## License

This project is licensed under the GPLv3 or later - see [COPYING](COPYING) file for details.

## Authors

* **[Anton Filimonov](https://github.com/variar)**
* *Initial work* - **[Nicolas Bonnefon](https://github.com/nickbnf)**

See also the list of [contributors](https://klogg.filimonov.dev/docs/getting_involved/#contributors) who participated in this project.

### plogg

The Python plugin system, the bundled plugins and the features that build on them (such as Edit line and Go to offset)
were developed by **[elpiesor](https://github.com/elpiesor)** with the help of
[Claude Code](https://claude.com/claude-code) (Anthropic). Everything else is the work of the klogg and glogg authors above.

**[Back to top](#table-of-contents)**
