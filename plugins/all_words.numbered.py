"""Find lines containing all search terms, in any order and ignoring case."""

import sys

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "All words"

terms = sys.argv[1].casefold().split()
if not terms:
    sys.exit("Enter at least one search term.")

for number, line in enumerate(sys.stdin, 1):
    folded = line.casefold()
    if all(term in folded for term in terms):
        print(f"{number}:{line}", end="")
