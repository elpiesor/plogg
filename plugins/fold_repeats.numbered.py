"""Collapse consecutive identical lines containing the literal search text."""

import sys
from itertools import groupby

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "Fold repeats"

pattern = sys.argv[1]
number = 1
for line, group in groupby(sys.stdin, key=lambda row: row.rstrip("\n")):
    count = sum(1 for _ in group)
    if pattern in line:
        print(f"{number}:{count}x {line}")
    number += count
