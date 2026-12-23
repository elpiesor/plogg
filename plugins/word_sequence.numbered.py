"""Show complete, ordered sequences and all intervening lines."""

import re
import sys

PLUGIN_NAME = "Word sequence"
PLUGIN_TYPE = "filter"
PLUGIN_ROWS = "spans"
PLUGIN_ORDER = "ascending"
PLUGIN_SEARCH_OPTIONS = "case regex"
PLUGIN_HINT = 'Enter terms in order, e.g. "connection opened" error "connection closed"'



def parse_terms(query):
    """Only double quotes group words. Leave regex escapes intact."""
    terms = []
    part = []
    quoted = False
    i = 0
    while i < len(query):
        char = query[i]
        i += 1
        if char == "\\" and i < len(query) and query[i] == '"':
            part.append('"')
            i += 1
        elif char == '"':
            quoted = not quoted
        elif char.isspace() and not quoted:
            if part:
                terms.append("".join(part))
                part.clear()
        else:
            part.append(char)
    if quoted:
        sys.exit("Missing closing double quote.")
    if part:
        terms.append("".join(part))
    return terms


def utf16_span(original, text, match):
    start, end = match.span()
    if original.isascii():
        return start, end - start
    if len(original) != len(text):
        # Case folding may expand one character into several, e.g. ß -> ss.
        pos = 0
        for index, char in enumerate(original):
            pos += len(char.casefold())
            if pos > match.start() and pos - len(char.casefold()) <= match.start():
                start = index
            if pos >= end:
                end = index + 1
                break
    return (len(original[:start].encode("utf-16-le")) // 2,
            len(original[start:end].encode("utf-16-le")) // 2)


def ranges(stream, terms, fold):
    step = 0
    offset = 0
    spans = {}
    for number, raw in enumerate(stream, 1):
        original = raw.decode("utf-8", errors="replace").rstrip("\r\n")
        text = original.casefold() if fold else original
        cursor = 0
        while cursor <= len(text):
            match = terms[step].search(text, cursor)
            if not match:
                break
            if step == 0:
                first, start = number, offset
            if match.end() > match.start():
                spans.setdefault(number, []).append(utf16_span(original, text, match))
            cursor = max(match.end(), match.start() + 1)
            step += 1
            if step != len(terms):
                continue

            # Replay only complete ranges, keeping just the term positions.
            if first < number:
                stream.seek(start)
                for row in range(first, number):
                    yield row, stream.readline(), spans.get(row, [])
                stream.seek(offset + len(raw))
            yield number, raw, spans.get(number, [])
            spans = {}
            step = 0
        offset += len(raw)


def emit(number, raw, spans):
    positions = ",".join(f"{start}:{size}" for start, size in spans)
    sys.stdout.buffer.write(f"{number}[{positions}]:".encode() + raw)


def search(stream, terms, fold):
    # A row can end one sequence and start the next. Emit it just once.
    pending = None
    for number, raw, spans in ranges(stream, terms, fold):
        if pending and pending[0] == number:
            pending[2].extend(spans)
        else:
            if pending:
                emit(*pending)
            pending = number, raw, spans
    if pending:
        emit(*pending)


if __name__ == "__main__":
    regex = "--regex" in sys.argv[4:]
    match_case = "--match-case" in sys.argv[4:]
    words = parse_terms(sys.argv[1])
    if not words:
        sys.exit("Enter at least one search term.")
    fold = not regex and not match_case
    if fold:
        words = [word.casefold() for word in words]
    flags = re.IGNORECASE if regex and not match_case else 0
    try:
        patterns = [re.compile(word if regex else re.escape(word), flags) for word in words]
    except re.error as error:
        sys.exit(f"Invalid regex: {error}")
    search(sys.stdin.buffer, patterns, fold)
