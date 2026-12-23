"""Find lines containing all search terms, in any order.

The Match case, Use regex, Inverse and Boolean buttons of the search bar apply.
By default the terms are separated by spaces, matched as plain text and case
is ignored. With Boolean the query is an expression whose patterns are
enclosed in double quotes, like the native search: "error" and not("retry").
"""

import re
import sys

PLUGIN_TYPE = "filter"
PLUGIN_ORDER = "ascending"
PLUGIN_NAME = "All words"
PLUGIN_SEARCH_OPTIONS = "case regex inverse boolean"
PLUGIN_HINT = 'Words that must all appear, e.g. timeout server'

OPTIONS = sys.argv[4:]
MATCH_CASE = "--match-case" in OPTIONS
REGEX = "--regex" in OPTIONS
INVERSE = "--inverse" in OPTIONS
BOOLEAN = "--boolean" in OPTIONS
# Plain text is compared in folded case. A regex ignores case with a flag instead.
FOLD = not REGEX and not MATCH_CASE


def term_test(term):
    """A function telling whether the text of a line contains the term."""
    if REGEX:
        try:
            pattern = re.compile(term, 0 if MATCH_CASE else re.IGNORECASE)
        except re.error as error:
            sys.exit(f"Invalid regex {term!r}: {error}")
        return lambda text: pattern.search(text) is not None
    if FOLD:
        term = term.casefold()
    return lambda text: term in text


def tokenize(query):
    """Quoted patterns, parentheses and the operators and, or, not, & and |.

    Only \\" is an escape inside quotes, so regex escapes stay intact.
    """
    tokens = []
    i = 0
    while i < len(query):
        char = query[i]
        i += 1
        if char.isspace():
            continue
        if char == '"':
            part = []
            while True:
                if i >= len(query):
                    sys.exit("Missing closing double quote.")
                char = query[i]
                i += 1
                if char == "\\" and i < len(query) and query[i] == '"':
                    part.append('"')
                    i += 1
                elif char == '"':
                    break
                else:
                    part.append(char)
            tokens.append(("term", "".join(part)))
        elif char in "&|":
            tokens.append(("and" if char == "&" else "or", char))
        elif char in "()":
            tokens.append((char, char))
        else:
            start = i - 1
            while i < len(query) and not query[i].isspace() and query[i] not in '()&|"':
                i += 1
            word = query[start:i]
            if word.lower() not in ("and", "or", "not"):
                sys.exit(f"Unexpected {word!r}: enclose patterns in double quotes.")
            tokens.append((word.lower(), word))
    return tokens


class Parser:
    """or < and < not, as in most languages. No eval: only the tests above run."""

    def __init__(self, tokens):
        self.tokens = tokens
        self.position = 0

    def peek(self):
        if self.position < len(self.tokens):
            return self.tokens[self.position][0]
        return None

    def take(self):
        token = self.tokens[self.position]
        self.position += 1
        return token

    def parse(self):
        if not self.tokens:
            sys.exit("Enter at least one pattern.")
        test = self.disjunction()
        if self.peek() is not None:
            sys.exit(f"Unexpected {self.tokens[self.position][1]!r}: join patterns with and, or.")
        return test

    def disjunction(self):
        parts = [self.conjunction()]
        while self.peek() == "or":
            self.take()
            parts.append(self.conjunction())
        return parts[0] if len(parts) == 1 else lambda text: any(part(text) for part in parts)

    def conjunction(self):
        parts = [self.negation()]
        while self.peek() == "and":
            self.take()
            parts.append(self.negation())
        return parts[0] if len(parts) == 1 else lambda text: all(part(text) for part in parts)

    def negation(self):
        kind = self.peek()
        if kind == "not":
            self.take()
            operand = self.negation()
            return lambda text: not operand(text)
        if kind == "(":
            self.take()
            inner = self.disjunction()
            if self.peek() != ")":
                sys.exit("Missing closing parenthesis.")
            self.take()
            return inner
        if kind == "term":
            return term_test(self.take()[1])
        if kind is None:
            sys.exit("The expression ends too early.")
        sys.exit(f"Unexpected {self.tokens[self.position][1]!r}.")


if BOOLEAN:
    matches = Parser(tokenize(sys.argv[1])).parse()
else:
    tests = [term_test(term) for term in sys.argv[1].split()]
    if not tests:
        sys.exit("Enter at least one search term.")
    matches = lambda text: all(test(text) for test in tests)

for number, line in enumerate(sys.stdin, 1):
    if matches(line.casefold() if FOLD else line) != INVERSE:
        print(f"{number}:{line}", end="")
