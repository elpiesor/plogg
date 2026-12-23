"""Extract each regex match, or the first capture group if present."""

import re
import sys

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "Regex extract"

try:
    pattern = re.compile(sys.argv[1])
except re.error as error:
    sys.exit(f"Invalid regex: {error}")

group = 1 if pattern.groups else 0
for number, line in enumerate(sys.stdin, 1):
    for match in pattern.finditer(line.rstrip("\n")):
        value = match.group(group)
        if value:
            print(f"{number}:{value}")
