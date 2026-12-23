"""Run grep on the log supplied on stdin, preserving its context separators."""

import os
import sys

PLUGIN_TYPE = "filter"
PLUGIN_ROWS = "numbered"
PLUGIN_ORDER = "ascending"
PLUGIN_ENCODING = "source"
PLUGIN_NO_MATCH_EXIT = "1"
PLUGIN_NAME = "grep -C2"

try:
    # Replace Python so that stopping the filter also stops grep.
    # klogg hides the line number and uses it to navigate to matches and context.
    os.execvp("grep", ["grep", "-n", "-C2", "--", sys.argv[1]])
except OSError as error:
    print(error, file=sys.stderr)
    sys.exit(2)
