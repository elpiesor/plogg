"""Collapse consecutive identical lines containing the search text.

The Match case, Use regex and Inverse buttons of the search bar apply: the text is
literal and case is ignored by default, and Inverse folds the other lines.
"""

import re
import sys
from itertools import groupby

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "Fold repeats"
PLUGIN_SEARCH_OPTIONS = "case regex inverse"

options = sys.argv[4:]
match_case = "--match-case" in options
inverse = "--inverse" in options

if "--regex" in options:
    try:
        regex = re.compile(sys.argv[1], 0 if match_case else re.IGNORECASE)
    except re.error as error:
        sys.exit(f"Invalid regex: {error}")
    contains = lambda line: regex.search(line) is not None
elif match_case:
    contains = lambda line: sys.argv[1] in line
else:
    folded = sys.argv[1].casefold()
    contains = lambda line: folded in line.casefold()

number = 1
for line, group in groupby(sys.stdin, key=lambda row: row.rstrip("\n")):
    count = sum(1 for _ in group)
    if contains(line) != inverse:
        print(f"{number}:{count}x {line}")
    number += count
