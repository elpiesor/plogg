"""Search the files of a folder and its subfolders, like `grep -rin`.

The query bar holds the phrase and a second input, declared with PLUGIN_FIELD,
holds the folder. The plugin does the searching itself and talks to klogg in JSON lines:
  * "filter" writes `path:line:text` rows to the output file and answers {"ok": true}.
    The command carries "pattern" (the phrase), "field" (the folder, possibly empty),
    and "matchCase" and "regex" for the Match case and Use regex buttons.
  * "activate" arrives when a result row is double-clicked. The plugin knows which
    file and line the row came from and answers with {"openFile": path, "line": n}.
"""

import json
import os
import re
import sys

PLUGIN_TYPE = "filter"
PLUGIN_NAME = "Search in directory"
PLUGIN_HINT = "Phrase to find. Double-click a match to open it."
PLUGIN_RUNTIME = "server"
PLUGIN_SEARCH_OPTIONS = "case regex"
PLUGIN_EVENTS = "activate"
PLUGIN_STANDALONE = "yes"
PLUGIN_FIELD = "Folder (empty: the folder of this file)"

# One (path, zero-based line) per row of the last result.
hits = []


def reply(**fields):
    print(json.dumps(fields), flush=True)


def is_binary(path):
    with open(path, "rb") as source:
        return b"\0" in source.read(8192)


def search_root(command):
    here = os.path.dirname(os.path.abspath(command["input"]))
    folder = os.path.expanduser(command.get("field", "").strip())
    root = os.path.normpath(os.path.join(here, folder)) if folder else here
    if not os.path.isdir(root):
        raise ValueError(f"Folder not found: {root}")
    return root


def run_filter(command):
    hits.clear()
    text = command["pattern"]
    try:
        matcher = re.compile(text if command.get("regex") else re.escape(text),
                             0 if command.get("matchCase") else re.IGNORECASE)
    except re.error as error:
        raise ValueError(f"Invalid regex: {error}")
    root = search_root(command)
    skipped = os.path.abspath(command["output"])
    with open(command["output"], "w", encoding="utf-8", newline="\n", errors="backslashreplace") as out:
        for folder, folders, names in os.walk(root):
            folders.sort()
            for name in sorted(names):
                path = os.path.join(folder, name)
                if os.path.islink(path) or os.path.abspath(path) == skipped:
                    continue
                try:
                    if is_binary(path):
                        continue
                    shown = os.path.relpath(path, root)
                    with open(path, "rb") as source:
                        for number, raw in enumerate(source):
                            line = raw.decode("utf-8", errors="replace").rstrip("\r\n")
                            if matcher.search(line):
                                hits.append((path, number))
                                print(f"{shown}:{number + 1}:{line}", file=out)
                except OSError:
                    continue  # Unreadable files are skipped, as with grep -s.


for request in sys.stdin:
    try:
        command = json.loads(request)
        if command["mode"] == "filter":
            run_filter(command)
            reply(ok=True)
        elif command["mode"] == "activate":
            if 0 <= command["row"] < len(hits):
                path, number = hits[command["row"]]
                reply(openFile=path, line=number)
    except Exception as error:
        reply(error=str(error))
