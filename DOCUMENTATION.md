# plogg documentation

## Table of Contents

1. [Getting started](#Getting-started)
1. [Exploring log files](#Exploring-log-files)
1. [Settings](#Settings)
1. [Keyboard commands](#Keyboard-commands)
1. [Command line options](#Command-line-options)


## Getting started

*plogg* can be started from the command line, optionally passing the
file to open as an argument, or via the desktop environment's menu or
file association. If no file name is passed, *plogg* will initially open
the most recent file.

The main window is divided into three parts: the top displays the log
file. The bottom part, called the "filtered view", displays the results of
the search. The line separating the two contains the regular expression
used as a filter.

Entering a new regular expression or a simple search term will update
the bottom view, displaying the results of the search. The lines
matching the search criteria are listed in order in the results, and are
marked with a red circle in both windows.

## Exploring log files

Regular expressions are a powerful way to extract the information you
want from the log file. *plogg* uses *extended regular
expressions*.

One of the most useful regexp features when exploring logs is the
*alternation* feature, using parentheses and the | operator. It searches for
several alternatives and displays several line types in the
filtered window, in the same order they appear in the log file.

For example, to verify that every connection opened is also closed, one
can use an expression similar to:

`Entering (Open|Close)Connection`

Any 'open' call without a matching 'close' will immediately stand out
in the filtered window. The alternation also works with the whole search
line. If you would like to know what kind of connection has
been opened:

`Entering (Open|Close)Connection|Created a .* connection`

`.*` will match any sequence of characters on a single line, but *plogg*
will only display lines with a space and the word `connection` somewhere
after `Created a`

Sometimes alternation using regular expression syntax is cumbersome.
For such cases *plogg* can do logical search pattern combinations using
`and`, `or`, and `not` operators. This mode can be enabled using button
from search input panel. In this mode all patterns must be enclosed in `"`.
Following logic operations are supported:

|Operator        |Actions                                                                   |
|----------------|--------------------------------------------------------------------------|
|`and`           |Logical AND, True only if x and y both match input line. (eg: `"x" and "y"`)|
|`or`            |Logical OR, True if either x or y match input line. (eg: `"x" or "y"`)      |
|`&`             |Similar to AND but with left to right expression short circuiting optimization  |
|`\|`             |Similar to OR but with left to right expression short circuiting optimization   |
|`not`           |Logical NOT, Negate the logical sense of the input. Input must be enclosed in `()` (eg: `not("x")`)|

*plogg* keeps track of used search patterns and provides autocomplete
for them. This history can be edited or cleared from the search text box context menu.
Autocomplete is case-sensitive if this option is selected for matching 
regular expressions. The size of autocomplete history is configured in general options.

In addition to the filtered window, the match overview on the right-hand
side of the screen offers a view of the position of matches in the log
file. Matches are shown as small red lines.

In addition to regexp matches, *plogg* enables its users to mark any
interesting line in the log. To do this, click on the round bullet in
the left margin in front of the line that needs to be marked. Or, select
the line and press the `'m'` hotkey.
To mark several lines at once select them and use the `'m'` hotkey or context menu.

By default, filtered view always shows all marked lines. It is possible to switch filtered
view mode to show either only the lines matching search pattern or only marked lines.

Marks also appear as blue lines in the match overview.

It is possible to quickly jump to a specific line using `Ctrl+L` shortcut.

*plogg* uses the Hyperscan library (or Vectorscan, its compatible fork) to perform regular expressions search. Hyperscan is very
fast, but it doesn't support some patterns, most notably any lookahead is not supported 
(check [hyperscan documentation](https://intel.github.io/hyperscan/dev-reference/compilation.html#pattern-support) for 
supported syntax). To overcome this *plogg* will switch to Qt regular expression engine with full PCRE syntax support
if Hyperscan can't handle the search pattern. However, in this case search will be significantly slower.

### Opening files

*plogg* provides several options for opening files:

* using dedicated open file item in `File` menu or toolbar
* dragging files from the file manager
* downloading files from a provided url
* providing one or many files via the command line
* using recent files or favorite menu items.

#### Archives

*plogg* can open archives (`zip`, `7z`, and `tar`). The archive is extracted
to a temporary directory and standard open file dialog is presented to
select files. The type of archive is determined automatically by file
content or extension.

*plogg* can open compressed files (`gzip`, `bzip2`, `xz`, `lzma`). Such files are
decompressed to a temporary folder and then opened. The compression type is
determined automatically by file content or extension.

#### Remote URLs

*plogg* can open files from remote URLs. In that case, *plogg* will
download the file to a temporary directory and open it from there.

#### Recent files

*plogg* saves a history of recent opened files. Up to 5 recent files are
available from the `File` menu.

#### Favorites

Opened files can be added to the `Favorites` menu either from
`Favorites->Add to Favorites` or from the toolbar.

This menu is used to provide fast access to files that are opened less
often and don't end up in the recent files section.

#### Clipboard

Pasting text from the clipboard to *plogg* also works. In this case, *plogg*
will save pasted text to a temporary file and open that file for
exploring.

#### Switching between opened files

Switching from one opened file to another can be done from the
`View->Opened files` menu or by using the `Ctrl+Shift+O` shortcut 
which displays special dialogue to choose between opened files.

### Encodings

*plogg* tries to guess the encoding of an opened file. If that guess happens to
be wrong, then the desired encoding can be selected from the `Encoding` menu.

### Predefined filters

If some search patterns are used very often they can be saved as predefined filters.
Predefined filters are configured from the `Tools` menu.

Predefined filters are added to a dropdown near the search input and allow to 
add several patterns to regular expression. Predefined filter has a name
which is displayed in the dropdown, a pattern to add to search regular expression
and a setting to treat pattern as a regular expression
or simple text search.

It is possible to save the current search pattern as a predefined filter from
search input context menu.

### Editing a line

Select a line and choose **Edit → Edit line…**, or right-click a line in
either pane. A linked result opens the corresponding source line. Generated
rows without source numbers cannot be edited from the results pane.

Choose **Review changes**, check the destination and press **Save**.
Cancel leaves the source untouched. Saving replaces the file atomically,
so the directory must be writable and have room for a second copy.
Use care with hard links, open log writers and extended file metadata.
Reopen the file if the source changed while you were editing.

* In JSON Viewer, change keys or scalar values while retaining the structure.
  Editing requires UTF-8 JSON with unique keys. Untouched tokens retain
  their original spelling and spacing, even in a single-line document.
* In Hex view, edit byte pairs. Keep the same number of bytes in the row.
* Main view plugins need an edit handler to map a change back to the source.

### Go to offset

Choose **Edit → Go to offset** or right-click in either pane. Offsets start
at byte zero. Enter decimal digits or prefix hexadecimal digits with
`0x` or `0X`. For example, `16` and `0x10` select the same byte.
The main view highlights the character containing that byte, including
multibyte characters. A line terminator appears as a highlighted end cell.
For a very long wrapped line, plogg turns wrapping off if necessary to
reveal the selection. Hex view selects the two hex digits of the original
byte. Other converted views use byte offsets in their rendered UTF-8 text.

### Python plugins

Open **Plugins** and check a plugin. You can do this before opening a file
or while viewing one. The menu shows which plugins are active on the current
tab. The most recent choice also applies to newly opened files in that window.
The toolbar identifies the main view plugin next to the file path. The search
bar identifies the filter next to the query. A plugin that handles both
appears in both places.

A filter changes only the lower pane. Selecting a different main view
reloads the original file. Choose **Plugins → Use built-in search** to search
the displayed rows with plogg, or **Disable all plugins** to return to the
original file and built-in search. **Stop** cancels a conversion or search.

**Marks**, **Matches** and **Marks and matches** work with plugin filters.
Mark a linked row in either pane. Combined mode preserves the transformed
text of a matching row and adds missing marks in source order for bundled
plugins. Custom plugins can reorder results, so extra marks follow their
output. Generated rows without a source number cannot be marked.

#### JSON Viewer

Select **Plugins → JSON Viewer** to format one JSON document on opening.
Opening a file leaves it unchanged. Each tab keeps its own formatted
snapshot and reference index in memory until closed or reloaded. Use
Reload after external edits. Plain queries match formatted text. The
**Match case**, **Use regex** and **Inverse** buttons apply to them: with
**Match case** off case is ignored, with **Use regex** the query is a Python
regular expression and **Inverse** lists the lines that do not match. The
`ref:` and `path:` queries below are exact and ignore these buttons. Try the following with
`{"items":[{"id":42}],"userId":42,"link":{"$ref":"#/items/0"}}`.

- `ref:42` finds references to ID 42.
- `ref:#/items/0` finds pointer references and references to that object's
  `id`, `_id` or `$id`.
- `path:/items/0` displays the object's full range using JSON Pointer.

Reference detection recognizes `$ref`, `ref`, `refs` and keys ending in
`Id`, `ID`, `_id` or their plurals. It does not resolve external documents.
Select a line and open **Plugins → JSON Explorer** (requires Tkinter).
Double-click a node to select its opening line in the main view without changing the filter.
Choose a node and press **Show object** or **Find references**. Click
a result in plogg to navigate to its formatted source row.

#### Open via SSH

Choose **Plugins → Open via SSH…** and enter a URL such as
`ssh://user@host:2222/var/log/app.log`. Host aliases and connection sharing
follow the local OpenSSH configuration. Use a known host and noninteractive
authentication such as an SSH agent. The remote system must support
a POSIX shell and `cat`. The plugin downloads a local temporary snapshot.
Reopen the URL to refresh it. **Edit line…** asks before updating the
remote file and refreshing the local copy. Saving requires Python 3 on the
host, directory write access and a writable regular file owned by the SSH
user without hard links. The remote helper checks the downloaded content
against the host before replacement. If the connection drops during a save,
reopen the URL to check whether the remote file changed.

#### Filters

Select **Plugins → grep -C2**, enter a
pattern such as `ERROR`, and press Return. The lower pane shows each match
with up to two lines before and after it. Overlapping groups merge and
`--` separates disjoint groups. Click a match or a context line to select
it in the original log. Clicking a group separator leaves the selection
unchanged. The **Match case**, **Use regex** and **Inverse** buttons apply:
the pattern is literal text unless **Use regex** is on, when grep uses extended
regular expressions. **Inverse** shows the lines that do not match, with their
context.

Select **Plugins → Search in directory** to search a folder and all of its subfolders.
You can do this in an empty plogg: it opens a blank tab with the search bar, and the
folder starts as your home folder.
Type the phrase in the search bar and, in the **Folder** box beside it, the folder
to search. Leave the box empty to search the folder of the original file, or
enter a path relative to that folder. The **Match case** and **Use regex**
buttons apply: by default the text is literal and case is ignored, and with
regex enabled it is a Python regular expression. Results look like the output of
`grep -rin`: each row is `path:line:text`, with the path relative to the searched
folder. Double-click a row to open the file in a new tab next to the current one,
with the line selected. The new tab has no plugin, like any file opened without
one, and the plugins remembered for the window are left as they were. If the file
is already open, plogg switches to its tab and selects the
line. A file shown in a converted view, such as Hex view, is only brought to the
front. Binary files, symbolic links and files that cannot be read are skipped.
The plugin is written in Python and uses the server protocol below.

Five more filters work with UTF-8 logs. Click any result to jump to its
source line.

- **All words** finds every line containing all the space-separated terms,
  in any order. Try `timeout server`. The **Match case**, **Use regex**,
  **Inverse** and **Boolean** buttons apply. A term is plain text, or a Python
  regular expression with **Use regex**. **Inverse** lists the lines that do not
  contain all the terms. With **Boolean**, write each pattern in double quotes
  and combine them with `and`, `or`, `not`, `&`, `|` and parentheses, as in
  the built-in search, for example `"error" and not("retry")`. `and` binds
  tighter than `or`. Use `\"` for a literal double quote inside a pattern.
- **Word sequence** uses the crawler's **Match case** and **Use regex**
  buttons. Double quotes group words into a single term. For example,
  `"connection opened" error "connection closed"` shows all lines from
  the opening phrase through the closing phrase when `error` occurs between
  them. Each phrase matches within one line. Spaces inside quotes are
  preserved. Use `\"` for a literal double quote.
  With regex enabled, each term is a Python regular expression, as in
  `"Connection (opened|established)" "Error code: \d+" "Connection closed"`.
  Scanning resumes after the last term. Shared lines appear once and
  incomplete sequences are skipped. Matched terms in both panes use the
  Ctrl+F highlight color (yellow by default).
- **Fold repeats** groups consecutive identical lines containing a string
  such as `retry`. Each result shows the count and links to the
  first line in the group. The **Match case**, **Use regex** and **Inverse**
  buttons apply: the string is literal text unless **Use regex** is on, and
  **Inverse** folds the lines that do not contain it.
- **JSON field** extracts a value from each JSON log record, one record per
  line. Try `http.status` for a nested field. Invalid records and records
  without the field are skipped.
- **Regex extract** lists each nonempty match of a Python regular expression.
  If the expression contains a capture group, it lists the first group's
  value instead. Try `id=(\d+)` to extract just the numbers. The
  **Match case** button applies. **JSON field** takes a field path, so
  the search buttons do not.

#### Hex view

Choose **Plugins → Hex view** and open a binary file. The upper pane shows the
original bytes in rows of 16, with a hexadecimal offset on the left and
printable ASCII on the right. Dots stand for nonprintable bytes. The first conversion creates a temporary text file roughly
five times the input size. Only confirmed edits change the original. Use Reload to
regenerate the view after changes on disk. A filter such as **grep -C2**
searches the rendered dump when selected in place of the Hex view filter.

With the Hex view filter active, enter a query and press Return. Click a result to select
its row in the upper pane. Matches spanning two rows show both rows.

- `Hello` searches for the UTF-8 bytes of the text. The **Match case** and
  **Use regex** buttons apply to text. With **Match case** off, only ASCII
  letters ignore case. With **Use regex** the query is a Python regular
  expression over the bytes, where `.` also matches a newline and `\x00`
  stands for a zero byte. A match longer than 64 KiB may be missed.
- `DE AD BE EF`, `hex:DEADBEEF` and `hex:00` search for byte sequences. Bytes
  are always exact. Prefix a query with `text:` to force literal text, even with
  **Use regex**, as in `text:DE AD`.
- `@0x100:256` shows the rows covering 256 bytes from offset 0x100.
  Offsets and lengths may be decimal or prefixed with `0x`. Omit the
  length to show everything from that offset to the end of the file.

#### Turning plugins off

If a plugin gets in the way, for example because *plogg* misbehaves or
crashes when it starts, you can switch plugins off without uninstalling
anything.

**All plugins.** Any of these turns the plugin system off for the whole program:

- Start *plogg* with `--no-plugins`. This affects that run only.
- Clear **Enable plugins** in **Settings → General**. It applies after a restart.
- Set `plugins.enabled=false` in the `[General]` section of `plogg.conf`. Edit
  the file while *plogg* is not running.

With plugins off, *plogg* does not read the plugin folder and does not start
Python. The **Plugins** menu holds one disabled entry, "Plugins are turned off".
Files open and search as usual. A saved session cannot bring a plugin back, and
because the session is saved without it, that choice is forgotten. If another
*plogg* is already running, start with `-m` so that `--no-plugins` is not
passed on to it, or close the running one first.

**One plugin.** Put the word `DISABLED` at the very start of its file, as its
first characters. A byte order mark may come before it, and a note may follow
on the same line:

```python
DISABLED because it crashes
PLUGIN_TYPE = "filter"
PLUGIN_NAME = "My plugin"
```

*plogg* then ignores the plugin: it is not listed, cannot be chosen and is not
restored from a session. Only the beginning of the file is read, and the script
is never run. The word is not valid Python, so running a disabled script by hand
fails. Remove the word to use the plugin again. Only the exact word at the very
start counts, not `# DISABLED`, a space before it, a later line, or a longer
name such as `DISABLED_NOTE`.

#### Requirements and platform support

**Tested on Linux only.** The plugin system was written and tested on Linux
Mint 22 (X11) with Qt 5.15.2 and Python 3.12. The automated tests ran with
`-platform offscreen`. It has not been built or run on Windows or macOS.

**Python**

- Python 3.7 or later. This is the lowest version that understands the
  `-X utf8` switch plogg passes. Only 3.12 has been tried.
- plogg starts the first `python3` found on `PATH`, for one-shot plugins, server
  plugins and the helper commands (`--locate`, `--edit-text` and `--edit-line`).
- `PATH` is the one of the process that started plogg. A file manager or
  desktop launcher can give plogg a shorter `PATH` than your terminal has, so
  a Python that works in a terminal may not be found. The plugin then fails to
  start and plogg shows an error, for example "Python 3 was not found on PATH."
- Scripts run in isolated mode (`python3 -I -X utf8`). Only the standard
  library can be imported. Packages installed with `pip`, `PYTHON*`
  environment variables and the folder of the script are ignored, so a plugin
  must be a single self-contained file.
- Tkinter is needed only for **JSON Explorer**. Some Linux distributions ship it
  separately, for example as `python3-tk`.

**Other programs**

- **grep -C2** runs `grep` and needs one with `-C` context support.
- **Open via SSH** runs the OpenSSH client `ssh` from `PATH`. Saving also needs
  Python 3 on the remote host, as described above.
- **grep -C2** and **Open via SSH** replace the Python process with the other
  program (`os.execvp`), so that Stop ends both. This relies on POSIX behavior.
- The other bundled plugins need nothing besides Python. **JSON Explorer**
  also needs Tkinter.

**Folders**

| What | Where |
| --- | --- |
| Bundled plugins | Inside the plogg program, no files to install. |
| Your plugins | `<config>/plogg/plugins/`, where `<config>` is Qt's generic configuration folder: `~/.config` or `$XDG_CONFIG_HOME`. |
| Plugin output | Temporary files in the system temporary folder (`/tmp`). They are removed automatically. |
| Downloaded and placeholder documents | A `plogg_temp_*` folder in the system temporary folder, removed when plogg exits. |

The portable build keeps its settings next to the program, but it reads your
plugins from the same plugin folder as the normal build.

The **Folder** box of **Search in directory** takes an absolute path, a path
relative to the folder of the open file, or a path starting with `~`. In an
empty plogg it starts in your home folder. Paths in `openFile` commands may be
absolute or relative to the folder of the original file.

#### Installing and writing plugins

See [Requirements and platform support](#Requirements-and-platform-support)
for the Python version, the folders plogg uses and what has been tested.
Plugin filters search the whole input. Native search limits
and automatic refresh do not apply, and a plugin shows only the search
buttons it declares with `PLUGIN_SEARCH_OPTIONS`. The result appears after the
plugin exits and plogg indexes its temporary output file. Line numbers
refer to the output, which may contain entirely new text. Use Stop to
cancel a running filter.

To add a plugin, save a trusted `.py` file in the plugin folder, which is
`~/.config/plogg/plugins/` on Linux (or `$XDG_CONFIG_HOME/plogg/plugins/`).
Create the folder if needed. Scripts run with your user permissions. Other
systems use a different folder; see the requirements below.

Opening **Plugins** reads metadata without running scripts. Each script
must declare a literal `PLUGIN_TYPE` or it is omitted from the menu.

| Declaration | Behavior |
| --- | --- |
| `PLUGIN_TYPE = "open"` | Receive a URL in `sys.argv[1]` and stream file bytes to stdout. |
| `PLUGIN_TYPE = "main"` | Convert the original file to UTF-8 rows for the main view. |
| `PLUGIN_TYPE = "filter"` | Filter the main view's file, including converted rows. |
| `PLUGIN_TYPE = "both"` | Convert the original file and filter its bytes. Link results to the converted rows. |

Set each declaration, including `PLUGIN_NAME`, on its own line in the first 8 KiB of
the UTF-8 file. Use a single- or double-quoted string without escape
sequences. If the name is missing, blank or an expression, the list shows
the full filename. Hover over a menu entry to see its role and path.
An optional `PLUGIN_HINT` string describes the search syntax.

Optional declarations describe how plogg should treat a plugin. Bundled
plugins use only these, so a script of your own can do the same.

| Declaration | Behavior |
| --- | --- |
| `PLUGIN_ROWS = "numbered"` | Filter rows start with `N:` or `N-`, as in `*.numbered.py`. |
| `PLUGIN_ROWS = "spans"` | Rows start with `N[start:length,...]:`. The spans are highlighted. |
| `PLUGIN_ORDER = "ascending"` | Source line numbers never decrease, which speeds up combined marks. |
| `PLUGIN_ENCODING = "source"` | The output keeps the encoding of the source. Otherwise it is UTF-8. |
| `PLUGIN_NO_MATCH_EXIT = "1"` | This exit status without an error message means no output. |
| `PLUGIN_EVENTS = "activate"` | A server filter is told about double-clicked rows. |
| `PLUGIN_STANDALONE = "yes"` | The plugin needs no open file. Choosing it with nothing open opens an empty document to search from. |
| `PLUGIN_FIELD = "Folder"` | Shows a second input with this placeholder beside the query. A server filter receives its text as `field`. |
| `PLUGIN_SAVE = "patch"` | An open plugin that can write an edit back with `--save`. |
| `PLUGIN_OFFSETS = "source"` | Go to offset counts bytes of the original file. The script answers `--locate`. |
| `PLUGIN_EDIT_PROMPT = "plugin"` | The script answers `--edit-text` with the text to edit. |
| `PLUGIN_RUNTIME = "server"` | Keep one Python process running for the tab and talk to it in JSON lines. See [Server plugins](#Server-plugins). |
| `PLUGIN_GUI = "My explorer"` | Add this action to the Plugins menu of a server filter. It sends the plugin a `gui` command. |
| `PLUGIN_EDIT = "line"` | The rows of a main view plugin can be edited. The script answers `--edit-line`. |
| `PLUGIN_SEARCH_OPTIONS = "case regex inverse boolean"` | Show these buttons of the search bar and pass their state to the plugin. Name any of `case` (Match case), `regex` (Use regex), `inverse` (Inverse) and `boolean` (Boolean), separated by spaces. The buttons a plugin does not name are hidden while it is selected. Unknown words are ignored. |

#### Plugin API

There is no *plogg* module to import. A plugin is one self-contained script,
and its API has three parts: the **declarations** at the top of the file
(described above), the **command line and standard streams** the script is
started with, and the **JSON messages** it exchanges with *plogg*. Scripts run
as `python3 -I -X utf8`, so only the standard library is available.

A plugin is one of two kinds:

| Kind | Declared as | plogg runs it | Use it when |
| --- | --- | --- | --- |
| One-shot | the default | once for every conversion or search, then it exits | The result depends only on the input file and the query. |
| Server | `PLUGIN_RUNTIME = "server"` | once per tab, and it keeps running | The plugin keeps state, shows a window, or sends commands to *plogg*. |

Plugins of type `open` and the helper commands below are always one-shot.

##### One-shot plugins

*plogg* runs `python3 -I -X utf8 script QUERY INPUT MODE`.

| What | Content |
| --- | --- |
| `sys.argv[1]` | The query exactly as typed. Empty in `main` mode. |
| `sys.argv[2]` | The path of the input file. |
| `sys.argv[3]` | `main` to convert the file for the main view, or `filter` to search it. |
| `--match-case`, `--regex`, `--inverse`, `--boolean` | Added after the mode, in this order, for each option the plugin names in `PLUGIN_SEARCH_OPTIONS` (`case`, `regex`, `inverse`, `boolean`) whose button is checked. |
| Standard input | The bytes of the input file. Read `sys.stdin.buffer` for other encodings. |
| Standard output | The rows, one per line, in UTF-8. With `PLUGIN_ENCODING = "source"` they keep the encoding of the source. |
| Exit status | `0` means success, including no rows. Anything else is a failure, and the text the plugin wrote to standard error is shown. With `PLUGIN_NO_MATCH_EXIT`, that status and an empty standard error mean no matches. |

A filter is not started for an empty query. It sees the file shown in the main
view, which holds the converted rows when a main view plugin converted the file.
A plugin of type `both`, or one that declares `PLUGIN_EVENTS`, gets the original
file instead. *plogg* reads the output after the plugin exits. **Stop** ends
the process.

A plugin of type `open` runs as `python3 -I -X utf8 -c SCRIPT URL`. The URL that
the user typed is `sys.argv[1]`. Write the bytes of the file to standard
output and exit with `0`. *plogg* opens them as a temporary copy. On failure,
write the reason to standard error and exit with a nonzero status.

##### Server plugins

*plogg* starts `python3 -I -u -X utf8 script` when a tab first needs the plugin
and keeps it running. It sends **commands**, one JSON object per line, on
standard input. The plugin sends **replies**, one JSON object per line, on
standard output and flushes after each. A server plugin is a loop:

```python
import json
import sys

for line in sys.stdin:
    command = json.loads(line)
    if command["mode"] == "filter":
        ...
```

- Commands arrive one at a time. Do not start the next job before you reply.
- Use standard output only for replies. Any other line ends the running request
  with "Invalid plugin response." Print diagnostics to standard error. If the
  process exits during a request, the end of its standard error is shown.
- **Stop** ends the process. The next request starts a new one with an empty
  state. Closing the tab ends it too. A changed script is used from the next start.

Commands that *plogg* sends. Every command has a `mode`:

| `mode` | Sent when | Other fields | Reply |
| --- | --- | --- | --- |
| `main` | A main view plugin converts a file. | `input`, the file. `pattern`, empty. `output`, the file to write the rows to. | `ok` or `error` |
| `filter` | The user starts a search. | `input`, `pattern` and `output`. `field` with `PLUGIN_FIELD`. `matchCase`, `regex`, `inverse` and `boolean`, booleans, each present when `PLUGIN_SEARCH_OPTIONS` names its option (`case`, `regex`, `inverse`, `boolean`). | `ok` or `error` |
| `gui` | The user chooses the `PLUGIN_GUI` action. | `input`. `line`, the zero-based source line of the current row. | none |
| `activate` | The user double-clicks a result row, with `PLUGIN_EVENTS = "activate"`. | `input`, the original file. `pattern`, the query. `row`, zero-based. `text`, the row as shown. | none, or any message below |

For `main` and `filter`, write the rows to `output`, close it, and only then reply.
Messages that the plugin sends:

| Message | Meaning |
| --- | --- |
| `{"ok":true}` | The `main` or `filter` request succeeded. Never send it for `gui` or `activate`. |
| `{"error":"text"}` | The request failed. *plogg* shows the text. |
| `{"query":"text"}` | A filter plugin asks *plogg* to put the text in the search box and search. Ignored while a request runs. |
| `{"selectLine":2}` | A main view plugin asks *plogg* to select a row of the main view. The number is zero-based. Out of range rows are ignored. |
| `{"openFile":"/path/to/file","line":41}` | A filter plugin asks the main window to show a line of a file. The line is zero-based, and a relative path refers to the folder of the original file. The file opens in a tab next to the current one, with no plugins and the line selected. If it is already open, *plogg* switches to its tab. A file shown through a converting plugin is only brought to the front. A path that is not an existing file is ignored. |

##### Helper commands

These run the script once with the flag as `sys.argv[1]`, a JSON object on
standard input and a JSON object on standard output. To report a problem, answer
`{"error":"reason"}` or exit with a nonzero status.

| Flag | Declared with | plogg sends | The plugin answers |
| --- | --- | --- | --- |
| `--locate` | `PLUGIN_OFFSETS = "source"` | `input`, the original file. `offset`, a byte offset as a decimal string. | `line`, the zero-based row of the main view. `column` and `width`, the range to select. |
| `--edit-text` | `PLUGIN_EDIT_PROMPT = "plugin"` | `before`, the rendered row. | `text`, the text to edit. `label`, a note shown above it. |
| `--edit-line` | `PLUGIN_EDIT = "line"` | `input`, the source path. `line`, zero-based, as a decimal string. `before`, the rendered row. `after`, the edited text. | `offset`, a decimal byte offset. `before` and `after`, nonempty hexadecimal byte strings. |
| `--save` | `PLUGIN_SAVE = "patch"` on an `open` plugin | Arguments `URL --save PATH`. `offset` as a decimal string, `length`, the number of bytes replaced, and `after`, in hexadecimal. | Print `saved` and exit with `0` within a minute. |

For `--edit-line`, read the file without changing it. *plogg* checks that the
bytes of `before` are in the file, asks for confirmation and applies the patch.
For `--save`, `PATH` is the local copy as it was before the patch, so the
plugin can check that the remote file still matches it. See `plugins/hex_view.numbered.py`
and `plugins/ssh_open.py`.

##### Rows of a filter

By default the rows a filter writes are plain text, not linked to the source.
`PLUGIN_ROWS` links them:

| Declaration | A row looks like | Effect |
| --- | --- | --- |
| none | `any text` | The row is shown as it is. |
| `PLUGIN_ROWS = "numbered"`, or a file named `*.numbered.py` | `12:text` or `12-text` | The prefix is the one-based source line followed by `:` or `-`, as in `grep -n`. *plogg* hides it and uses it to jump to the line and to mark it. |
| `PLUGIN_ROWS = "spans"` | `12[3:4,10:2]:text` | As above, and each `start:length` pair is highlighted. Both count UTF-16 code units of the source line. |

Declare `PLUGIN_ORDER = "ascending"` when the source line numbers never
decrease. Rows without a prefix stay unlinked.

##### Examples

Save this as `matches.numbered.py` in the plugin folder for clickable literal
matches in a UTF-8 log. It is a one-shot plugin.

```python
import sys

PLUGIN_TYPE = "filter"
PLUGIN_NAME = "Literal matches"

pattern = sys.argv[1]
for number, line in enumerate(sys.stdin, 1):
    if pattern in line:
        print(f"{number}:{line}", end="")
```

This server plugin, `find_in_folder.py`, searches the files of a folder. The
**Folder** box comes from `PLUGIN_FIELD`. Double-clicking a row opens that file
at that line in a new tab. It works with no file open because of
`PLUGIN_STANDALONE`. `plugins/search_in_directory.py` is a fuller version
with options, binary files and error messages.

```python
import json
import os
import sys

PLUGIN_TYPE = "filter"
PLUGIN_NAME = "Find in folder"
PLUGIN_HINT = "Text to find. Double-click a row to open it."
PLUGIN_RUNTIME = "server"
PLUGIN_EVENTS = "activate"
PLUGIN_STANDALONE = "yes"
PLUGIN_FIELD = "Folder (empty: the folder of this file)"

hits = []  # (path, zero-based line) for each row of the last result


def reply(**fields):
    print(json.dumps(fields), flush=True)


def search(command):
    folder = os.path.expanduser(command.get("field") or os.path.dirname(command["input"]))
    hits.clear()
    with open(command["output"], "w", encoding="utf-8", newline="\n") as out:
        for root, _, names in os.walk(folder):
            for name in sorted(names):
                path = os.path.join(root, name)
                if path == command["output"]:
                    continue
                try:
                    with open(path, encoding="utf-8", errors="replace") as source:
                        for number, line in enumerate(source):
                            if command["pattern"] in line:
                                hits.append((path, number))
                                out.write(f"{os.path.relpath(path, folder)}:{number + 1}:{line.rstrip()}\n")
                except OSError:
                    pass


for text in sys.stdin:
    command = json.loads(text)
    if command["mode"] == "filter":
        try:
            search(command)
        except OSError as error:
            reply(error=str(error))
        else:
            reply(ok=True)
    elif command["mode"] == "activate" and command["row"] < len(hits):
        path, number = hits[command["row"]]
        reply(openFile=path, line=number)
```

To try a plugin, save it in the plugin folder and open the **Plugins** menu.
The menu reads the folder each time it opens, so there is no need to restart
*plogg*. A running server keeps the old code until it is stopped. Errors show in
the message area under the search bar. A few habits keep plugins safe:

- Declare the metadata as plain string literals on their own lines.
- Never run a shell. When calling another program, pass the arguments as a list.
- Read and write large files in a stream, not all at once.
- Write diagnostics to standard error, and keep standard output for the protocol.

### Using highlighters

*Highlighters* can colorize some lines of the log being displayed
to draw attention to lines indicating an error, or to associate
a color with a certain type of event. 

Highlighters are grouped into sets. One set of highlighters can be active
at any given time. The current active set can be selected using either the
context menu or the `Tools->Highlighters` menu.

Any number of highlighters can be defined in a single set.
Highlighter configuration includes a regular expression to match
as well as color options. Another option is to use plain text patterns
in cases when complex regular expression are unnecessary.
Highlighters don't have support for logical search pattern combinations.

Each highlighter can be configured to apply foreground and 
background colors either to the whole line that matched its regular
expression or only to matching parts of the line. In the latter case,
if the regular expression contains capture groups then only the captured
parts of the matching line are highlighted.

It is possible to set a color variance. In that case different strings
that match the same regular expression will have slightly different color.

Any number of highlighters set can be applied to opened file using either 
the context menu or the main menu.

The order of highlighters in the set and the order of sets in configuration is important.
For each line all highlighters are tried from bottom to top. Each new matching 
highlighter overrides colors for the current line. 

Highlighter configuration can be exported to a file and 
imported on another machine. Each set is identified
by unique id. Only new sets are imported from the file. Please export the file
with a `.conf` extension to ensure *plogg* will be able to import it.

### Color labels

In addition to predefined highlighters sets it is possible to create quick highlight rules
from selected text. These are called color labels. By default, *plogg* has 9
color labels enabled. Adding color label to selected text is done either
via context menu or with shortcuts `Ctrl+Shift+1-9`. Any number of 
strings can be marked with a single color label. Also the is `Ctrl+D` shortcut
that applies the next color label to selected text.

To remove color label from selected text either select the text and use 
context menu to set color label to `None` or use `Ctrl+Shift+0` shortcut that
will remove all color labels.

The colors that are used for text highlight can be configured from the color labels
tab of highlighters configuration dialog.

More color labels can be added on the same tab with **Add color label**. The new label gets
a name and colors of its own, which can be changed like those of the other labels. It is
listed in the context menu and used by the `Ctrl+D` shortcut, unless **Include into cycle**
is cleared for it. The shortcuts `Ctrl+Shift+1-9` stay bound to the first nine labels, so the
added labels are chosen from the context menu. **Remove last color label** removes the labels
that were added, one at a time, together with the words that were marked with them. The nine
default labels cannot be removed.

### Browsing changing log files

*plogg* can display and search through logs while they are written to
a disk. This might be the case when debugging a running program or
server. The log is automatically updated when it grows, but the
'Auto-refresh' option must be enabled if you want the search results to
be automatically refreshed.

The `'f'` key may be used to follow the end of the file as it grows (a
la `tail -f`).

*plogg* detects if new lines have been appended to the file or if the file has
been overwritten. In the former case, search results will be updated as new
matching lines appear in the file. If the file is overwritten, then
search results will be cleared. 

*plogg* has two options to distinguish appends from overwrites.
The general and more stable option is to recalculate the hash of the 
indexed part of the file and check if it matches current file on disk. 
This is reliable but can be slow for large files and for slow file systems
(e.g. network shares). The other option is to check hashes for only the 
first and last parts of the file. This usually works quickly 
but can skip over changes in the middle of the file. You can choose your 
preferred option in `Settings->File` tab.

The following file mode requires monitoring of the file system for any changes.
If native monitoring or polling are both disabled in settings, then the 
following file mode is also disabled.

### Scratchpad

Sometimes in log files there are text in base64 encoding, unformatted
xml/json, etc. For such cases *plogg* provides Scratchpad tool. Text can
be copied to this window and transformed to human-readable form.
Use context menu to either add data to the current scratchpad tab or 
replace its content with selected text. There are shortcuts `Ctrl+Z` and `Ctrl+Shit+Z` for these actions.

New tabs can be opened in Scratchpad using the `Ctrl+N` hotkey.

## Settings

### General

#### Search options

Determines which type of regular expression *plogg* will use when
filtering lines for the bottom window, and when using QuickFind.

*   Extended Regexp. The default, uses regular expressions similar to
    those used by Perl
*   Fixed Strings. Searches for the text exactly as it is written, no
    character is special

If incremental quickfind is selected, *plogg* will automatically restart
quickfind search when the search pattern changes.

Turning on highlight of matched text will cause the text that matched the
search pattern to be highlighted in both main view and filtered view.
Enabling color variation will cause the highlight color of different strings
that match the same pattern be slightly different.

Search size history controls the number of patterns that are saved for autocompletion
in the search input box.

Turning on option to run search on add or replace pattern will cause *plogg* to
immediately perform search when pattern is update from context menu.

#### Session options

*   Load last session -- if enabled, *plogg* will reopen files that were
    opened when *plogg* was closed. View configuration, marked lines and
    `follow` mode settings are restored for each file.
*   Follow file on load -- if enabled, *plogg* will enter `follow` mode
    for for all new opened files.
*   Minimize to tray -- if enabled, *plogg* will minimize to tray instead
    of closing main window. Use tray icon context menu of `File->Exit`
    to exit application.
*   Enable multiple windows -- if enabled *plogg* will allow opening
    more than one main window using `File->New window`. In this mode last
    closed windows will be saved to open session on next *plogg* start.
    When exiting *plogg* using `File->Exit` all windows are saved and
    will be reopened.

#### Version checking options

If version checking is enabled then plogg will try to grab a version
information file from the GitHub repository of plogg and see if a new version has been released
once per week. The file is `latest.json` in the root of the repository. It names the newest
version, `stable` and `ci`, and the page to open when it is newer than the one that is running.
plogg has no releases yet, so nothing is reported until the first one is published.

#### Plugin options

**Enable plugins** turns the whole plugin system on or off. It is read when
*plogg* starts, so a change applies after a restart. The setting is stored as
`plugins.enabled` in the `[General]` section of `plogg.conf`. See
[Turning plugins off](#Turning-plugins-off).

### View

#### Font

The font used to display the log file. A clear, monospace font (like the
free, open source, [DejaVu Mono](http://www.dejavu-fonts.org) for
example, is recommended.

Font antialiasing can be forced if auto-detected options result in low-quality
text rendering.

Font size can be changed from either main or filtered view using `Ctrl+Mouse wheel`
to zoom in/out.

#### Style

Qt usually comes with several options for drawing application widgets.
By default, *plogg* uses a style that matches current operating systems.
Other styles can be chosen from the dropdown menu.

*plogg* will try to respect current display manager theme and to
use white icons for dark themes. 

Another option is to select Dark or Windows Dark style. In this case *plogg*
will use a custom dark mode stylesheet. 

#### High DPI

Options in this group can be used in case *plogg* window looks 
bad on High DPI monitors. Usually, Qt detects the correct settings.
However, these options may be useful, especially for non-integer
scale factors manual overrides.

#### Miscellaneous

Some log files contain ANSI color codes to be displayed by terminals with
color support. These color codes create visual noise, so *plogg* provides
an option to hide them from both main and filtered view. However, enabling
this option will cause regular expression search to be slower.

### File

#### File change monitoring

If file change monitoring is enabled, *plogg* will use facilities
provided by the operating system to reload the file when data is changed on the
disk.

Sometimes this kind of monitoring is unreliable on
network shares or directories mounted via sftp. In that case, polling can
be enabled to make *plogg* check for changes.

*plogg* tries to detect if the file was changed in the already indexed
area. This mechanism involves hash recalculation and can be slow for
large files and network filesystems. If fast modification detection
is enabled *plogg* will check hash for the first and last parts of
changed files. This is faster but can skip over changes in the middle of
the file. This feature should be used with caution.

It is possible to enable follow file mode by scrolling past the end of file.
This behavior can be disabled.

#### Encoding

*plogg* tries to detect file encoding automatically. If encoding detection
is not required then it is possible to specify the encoding that will be
used for all new opened files.

#### Archives

If extract archives is selected then *plogg* will detect if opened file
is of one of supported archives type or a single compressed file and
will ask user permission to extract archives content to a temporary folder.

If you do not want *plogg* to ask for permission, check 
"extract archives without confirmation" option.

#### File download

By default, *plogg* will not download files using HTTPS if certificates
can't be checked. In some development environments self-signed 
certificates are used. In this case, *plogg* can be instructed to ignore
SSL errors.

### Advanced options

These options refer to the customization of performance related settings.

If parallel search is enabled, *plogg* will try to use several CPU cores
for regular expression matching. This does not work with quickfind.

*plogg* has several strategies for regular expression search based on file 
encoding. By default, it is optimized for files with UTF8 or single-byte
encodings. If most of the files are in multi-byte encodings then enabling
search optimization for non-latin encodings could improve performance.

If search results cache is enabled, *plogg* will store numbers of lines
that matched the search pattern in its memory. Repeating searches for the same
pattern will not go through all files but will use cached line numbers
instead.

In case there is an issue with *plogg*, logging can be enabled with
a desired level of verbosity. Log files are saved to a temporary directory.
A log level of 4 or 5 is usually enough. Enabling logging can slow down 
regular expressions search.

## Keyboard commands

*plogg* keyboard commands try to approximately emulate the default
bindings used by the classic Unix utilities *vi* and *less*.

The main commands are:

|Keys            |Actions                                                           |
|----------------|------------------------------------------------------------------|
|arrows          |scroll one line up/down or one column left/right                  |
|\[number\] j/k  |move the selection 'number' (or one) line down/up                 |
|h/l             |scroll left/right                                                 |
|\^ or \$        |scroll to beginning or end of selected line                       |
|\[number\] g    |jump to the line number given or the first one if no number is    |
|                |entered                                                           |
|G               |jump to the first line of the file (selecting it)                 |
|Shift+G         |jump to the last line of the file (selecting it)                  |
|Alt+G           |show jump to line dialog                                          |
|' or "          |start a quickfind search in the current screen                    |
|                |(forward and backward)                                            |
|n or N          |repeat the previous quickfind search forward/backward             |
|\* or .         |search for the next occurrence of the currently selected text      |
|/ or ,          |search for the previous occurrence of the currently selected text  |
|f               |activate 'follow' mode, which keep the display as the tail of the |
|                |file (like "tail -f")                                             |
|m               |put a mark on current selected line                               |
|\[ or \]        |jump to previous or next marked line                              |
|+ or -          |decrease/increase filtered view size                              |
|v               |switch filtered view visibility mode                               |
|                |(Marks and Matches -&gt; Marks -&gt; Matches)                     |
|F5              |reload current file                                               |
|Ctrl+S          |Set focus to search string edit box                               |
|Ctrl+Shift+O    |Open dialog to switch to another file                             |

All shortucts can be configured from the shortcuts tab in options dialog.

## Mouse navigation

Holding `Alt` while scrolling will scroll horizontally.
Holding `Shift` while scrolling will scroll faster.

## Command line options

In this fork the program is called `plogg` (`plogg_portable` is the portable build and `plogg_grep` the
console search tool).

|Switch             |Actions                                                   |
|-------------------|----------------------------------------------------------|
|-h, --help         |print help message and exit                               |
|-v, --version      |print version information                                 |
|-m,--multi         |allow multiple instance of plogg to run simultaneously (use together with -s)|                                    |
|-s,--load-session  |load the previous session (default when no file is passed)|
|-n,--new-session   |do not load the previous session (default when a file is passed) |
|-l,--log           |save the log to a file                                    |
|-f,--follow        |follow initial opened files                               |
|-d,--debug         |output more debug (include multiple times for more verbosity e.g. -dddd) |
|--no-plugins       |turn off the plugin system for this run, whatever the configuration says |

`--no-plugins` applies to the *plogg* process that it starts. If another *plogg* is
already running and `-m` is not given, the files are passed to that process and
the switch has no effect. See [Turning plugins off](#Turning-plugins-off).

