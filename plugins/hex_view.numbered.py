"""Hex and ASCII view of the original bytes."""

import json
import os
import re
import sys

PLUGIN_NAME = "Hex view"
PLUGIN_TYPE = "both"
PLUGIN_ORDER = "ascending"
PLUGIN_OFFSETS = "source"
PLUGIN_EDIT_PROMPT = "plugin"
PLUGIN_EDIT = "line"
PLUGIN_HINT = "Search for text or hex:DE AD BE EF, or show a byte range with @0x100:256."
PLUGIN_SEARCH_OPTIONS = "case regex"

WIDTH = 16
HEX = tuple(f"{value:02X}" for value in range(256))
ASCII = bytes(value if 32 <= value < 127 else 46 for value in range(256))


def format_row(offset, data, digits):
    left = " ".join(map(HEX.__getitem__, data[:8]))
    right = " ".join(map(HEX.__getitem__, data[8:]))
    text = data.translate(ASCII).decode("ascii")
    return f"{offset:0{digits}X}  {left:23}  {right:23}  |{text:16}|"


def rows(stream, query):
    offset, remaining = 0, None
    if query.startswith("@"):
        start, separator, count = query[1:].partition(":")
        try:
            offset = int(start, 0)
            if separator:
                remaining = int(count, 0)
            if offset < 0 or (remaining is not None and remaining <= 0):
                raise ValueError
            # Show the same aligned rows in both panes, even for an unaligned range.
            if remaining is not None:
                remaining += offset % WIDTH
                remaining = (remaining + WIDTH - 1) // WIDTH * WIDTH
            offset -= offset % WIDTH
            stream.seek(offset)
        except (ValueError, OverflowError, OSError):
            sys.exit("Invalid byte range. Use @offset or @offset:length, e.g. @0x100:256.")

    while remaining is None or remaining > 0:
        data = stream.read(WIDTH if remaining is None else min(WIDTH, remaining))
        if not data:
            break
        yield offset, data
        offset += len(data)
        if remaining is not None:
            remaining -= len(data)


def make_finder(query, match_case, use_regex):
    """Return find(window, start) -> (start, end) or None, and the length of the needle.

    Hex bytes (hex:DE AD, or just pairs of digits) are always exact. Other text is a
    regex when Use regex is on, unless it has the text: prefix. It ignores case only for
    ASCII letters when Match case is off.
    """
    exact = query.lower().startswith("hex:") or re.fullmatch(
        r"[\da-fA-F]{2}(?:\s+[\da-fA-F]{2})+", query)
    if exact:
        try:
            needle = bytes.fromhex(query.partition(":")[2] if ":" in query else query)
        except ValueError:
            sys.exit("Invalid hex bytes. Use pairs of digits, e.g. hex:DE AD BE EF.")
    else:
        needle = (query[5:] if query.startswith("text:") else query).encode("utf-8")
    if not needle:
        sys.exit("Enter bytes or text to search for.")

    literal = exact or not use_regex or query.startswith("text:")
    if exact or (literal and match_case):
        def find(window, start):
            pos = window.find(needle, start)
            return (pos, pos + len(needle)) if pos >= 0 else None
        return find, len(needle)

    flags = re.DOTALL | (0 if match_case else re.IGNORECASE)
    try:
        pattern = re.compile(re.escape(needle) if literal else needle, flags)
    except re.error as error:
        sys.exit(f"Invalid regex: {error}")

    def find(window, start):
        match = pattern.search(window, start)
        return match.span() if match else None
    return find, len(needle) if literal else 0


def matching_rows(stream, query, match_case=True, use_regex=False):
    find, size = make_finder(query, match_case, use_regex)

    # Look ahead one block so matches crossing a row or block boundary are complete.
    # A regex match cannot be longer than two blocks.
    block_size = max(65536, (size + WIDTH - 1) // WIDTH * WIDTH)
    block = stream.read(block_size)
    base = next_row = 0
    while block:
        following = stream.read(block_size)
        window = block + following
        span = find(window, 0)
        while span and span[0] < len(block):
            pos, end = span
            if end > pos:
                next_row = max(next_row, base + pos // WIDTH * WIDTH)
                while next_row < base + end:
                    start = next_row - base
                    yield next_row, window[start:start + WIDTH]
                    next_row += WIDTH
            span = find(window, pos + 1)
        base += len(block)
        block = following


def main():
    stream = sys.stdin.buffer
    query = sys.argv[1] if sys.argv[3] == "filter" else ""
    digits = 16 if os.fstat(stream.fileno()).st_size > 2**32 else 8
    if not query or query.startswith("@"):
        output = rows(stream, query)
    else:
        options = sys.argv[4:]
        output = matching_rows(stream, query, "--match-case" in options, "--regex" in options)
    for offset, data in output:
        row = format_row(offset, data, digits)
        # Filtered results link to the corresponding 16-byte row of the full dump.
        print(f"{offset // WIDTH + 1}:{row}" if query else row)


def edit_line(cmd):
    offset = int(cmd["line"]) * WIDTH
    with open(cmd["input"], "rb") as source:
        digits = 16 if os.fstat(source.fileno()).st_size > 2**32 else 8
        source.seek(offset)
        old = source.read(WIDTH)
    if format_row(offset, old, digits) != cmd["before"]:
        raise ValueError("The binary source has changed.")
    new = bytes.fromhex(cmd["after"])
    if len(old) != len(new):
        raise ValueError(f"Expected {len(old)} bytes.")
    print(json.dumps(dict(offset=str(offset), before=old.hex(), after=new.hex())))


def edit_text(cmd):
    # Edit only the byte pairs of the row, not the address or the ASCII column.
    row = cmd["before"]
    start = row.index(" ") + 2
    text = row[start:start + 48].strip()
    print(json.dumps(dict(text=text, label="Edit hexadecimal byte pairs without changing their count.")))


def locate(cmd):
    # Go to offset: the row and the column of the first hex digit of that byte.
    offset = int(cmd["offset"])
    size = os.path.getsize(cmd["input"])
    if not 0 <= offset < size:
        raise ValueError("Offset outside the file.")
    digits = 16 if size > 2**32 else 8
    byte = offset % WIDTH
    column = digits + 2 + 3 * byte + (1 if byte >= 8 else 0)
    print(json.dumps(dict(line=offset // WIDTH, column=column, width=2)))


COMMANDS = {"--edit-line": edit_line, "--edit-text": edit_text, "--locate": locate}


if __name__ == "__main__":
    if sys.argv[1:2] and sys.argv[1] in COMMANDS:
        try:
            COMMANDS[sys.argv[1]](json.load(sys.stdin))
        except Exception as error:
            print(json.dumps({"error": str(error)}))
        sys.exit(0)

    main()
