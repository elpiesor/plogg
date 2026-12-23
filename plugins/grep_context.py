"""Run grep on the log supplied on stdin, preserving its context separators.

The Match case, Use regex and Inverse buttons of the search bar apply: the text is
literal and case is ignored, Use regex switches to extended regular expressions
and Inverse shows the lines that do not match.
"""

import os
import sys

PLUGIN_TYPE = "filter"
PLUGIN_ROWS = "numbered"
PLUGIN_ORDER = "ascending"
PLUGIN_ENCODING = "source"
PLUGIN_NO_MATCH_EXIT = "1"
PLUGIN_NAME = "grep -C2"
PLUGIN_SEARCH_OPTIONS = "case regex inverse"

options = sys.argv[4:]
command = ["grep", "-n", "-C2"]
if "--match-case" not in options:
    command.append("-i")
command.append("-E" if "--regex" in options else "-F")
if "--inverse" in options:
    command.append("-v")

try:
    # Replace Python so that stopping the filter also stops grep.
    # plogg hides the line number and uses it to navigate to matches and context.
    os.execvp("grep", command + ["--", sys.argv[1]])
except OSError as error:
    print(error, file=sys.stderr)
    sys.exit(2)
