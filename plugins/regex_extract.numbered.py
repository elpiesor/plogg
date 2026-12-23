"""Extract each regex match, or the first capture group if present.

The Match case button of the search bar applies.
"""

import re
import sys

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "Regex extract"
PLUGIN_SEARCH_OPTIONS = "case"

# The query is always a regex. The Match case button decides whether case counts.
try:
    pattern = re.compile(sys.argv[1], 0 if "--match-case" in sys.argv[4:] else re.IGNORECASE)
except re.error as error:
    sys.exit(f"Invalid regex: {error}")

group = 1 if pattern.groups else 0
for number, line in enumerate(sys.stdin, 1):
    for match in pattern.finditer(line.rstrip("\n")):
        value = match.group(group)
        if value:
            print(f"{number}:{value}")
