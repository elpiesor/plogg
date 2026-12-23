"""Extract a dotted field path from one JSON object per line."""

import json
import sys

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "JSON field"

path = sys.argv[1].split(".")
for number, line in enumerate(sys.stdin, 1):
    try:
        value = json.loads(line)
        for key in path:
            value = value[key]
    except (ValueError, KeyError, TypeError, RecursionError):
        continue
    # Keep embedded newlines escaped so each result maps to one input line.
    print(f"{number}:{json.dumps(value, ensure_ascii=False)}")
