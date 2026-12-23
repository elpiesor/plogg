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


def matching_rows(stream, query):
    if query.lower().startswith("hex:") or re.fullmatch(r"[\da-fA-F]{2}(?:\s+[\da-fA-F]{2})+", query):
        try:
            needle = bytes.fromhex(query.partition(":")[2] if ":" in query else query)
        except ValueError:
            sys.exit("Invalid hex bytes. Use pairs of digits, e.g. hex:DE AD BE EF.")
    else:
        needle = (query[5:] if query.startswith("text:") else query).encode("utf-8")
    if not needle:
        sys.exit("Enter bytes or text to search for.")

    # Look ahead one block so matches crossing a row or block boundary are complete.
    block_size = max(65536, (len(needle) + WIDTH - 1) // WIDTH * WIDTH)
    block = stream.read(block_size)
    base = next_row = 0
    while block:
        following = stream.read(block_size)
        window = block + following
        pos = window.find(needle)
        while 0 <= pos < len(block):
            next_row = max(next_row, base + pos // WIDTH * WIDTH)
            while next_row < base + pos + len(needle):
                start = next_row - base
                yield next_row, window[start:start + WIDTH]
                next_row += WIDTH
            pos = window.find(needle, pos + 1)
        base += len(block)
        block = following


def main():
    stream = sys.stdin.buffer
    query = sys.argv[1] if sys.argv[3] == "filter" else ""
    digits = 16 if os.fstat(stream.fileno()).st_size > 2**32 else 8
    if not query or query.startswith("@"):
        output = rows(stream, query)
    else:
        output = matching_rows(stream, query)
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
