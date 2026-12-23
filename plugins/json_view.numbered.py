"""One JSON document per process. Line numbers refer to the formatted text."""
import json
import re
import sys
import threading
import queue
from urllib.parse import unquote

PLUGIN_NAME = "JSON Viewer"
PLUGIN_TYPE = "both"
PLUGIN_ORDER = "ascending"
PLUGIN_EDIT = "line"
PLUGIN_RUNTIME = "server"
PLUGIN_GUI = "JSON Explorer"
PLUGIN_HINT = "Text, ref:42, ref:#/items/0 or path:/items/0"
PLUGIN_SEARCH_OPTIONS = "case regex inverse"

rows, paths, references, objects = [], {}, {}, {}


def pointer(path, key):
    return path + "/" + str(key).replace("~", "~0").replace("/", "~1")


def render(value, path="", depth=0, prefix="", comma=False, field=""):
    start = len(rows)
    indent = "  " * depth
    line = indent + prefix
    if isinstance(value, (dict, list)) and value:
        mapping = isinstance(value, dict)
        rows.append(line + ("{" if mapping else "["))
        identity = value.get("id", value.get("$id", value.get("_id"))) if mapping else None
        objects[path] = str(identity) if identity is not None else "#" + path
        entries = value.items() if mapping else enumerate(value)
        for i, (key, child) in enumerate(entries):
            label = json.dumps(key, ensure_ascii=False) + ": " if mapping else ""
            render(child, pointer(path, key), depth + 1, label, i + 1 < len(value),
                   key if mapping else field)
        line = indent + ("}" if mapping else "]")
    else:
        line += json.dumps(value, ensure_ascii=False, allow_nan=False)
        if isinstance(value, (str, int)) and not isinstance(value, bool):
            if field in ("$ref", "ref", "refs") or re.search(r"(_ids?|Ids?|IDs?)$", field):
                target = str(value)
                if target.startswith("#"):
                    target = unquote(target)
                references.setdefault(target, []).append(start)
    rows.append(line + ("," if comma else ""))
    paths[path] = (start, len(rows))


def text_test(query, match_case, regex):
    """A function telling whether a formatted line contains the text."""
    if regex:
        try:
            pattern = re.compile(query, 0 if match_case else re.IGNORECASE)
        except re.error as error:
            raise ValueError(f"Invalid regex: {error}")
        return lambda row: pattern.search(row) is not None
    if match_case:
        return lambda row: query in row
    term = query.casefold()
    return lambda row: term in row.casefold()


def matches(query, match_case=False, regex=False, inverse=False):
    """path: and ref: queries are exact. The options apply to text."""
    if query.startswith("path:"):
        key = query[5:]
        if key not in paths:
            raise ValueError("Unknown JSON Pointer")
        return range(*paths[key])
    if query.startswith("ref:"):
        key = query[4:]
        hits = set(references.get(key, []))
        if key.startswith("#") and key[1:] in objects:
            hits.update(references.get(objects[key[1:]], []))
        return sorted(hits)
    test = text_test(query, match_case, regex)
    return (n for n, row in enumerate(rows) if test(row) != inverse)


def reply(**fields):
    print(json.dumps(fields), flush=True)


def object_at(row):
    # The innermost object containing the selected formatted line.
    return min((path for path in objects if paths[path][0] <= row < paths[path][1]),
               key=lambda path: paths[path][1] - paths[path][0], default="")


def explorer():
    import tkinter as tk
    from tkinter import ttk
    root = tk.Tk()
    root.title("JSON Explorer — " + filename)
    tree = ttk.Treeview(root, columns=("id",), height=18, selectmode="browse")
    tree.heading("#0", text="JSON Pointer")
    tree.heading("id", text="ID / reference")
    tree.column("#0", width=420)
    scroll = ttk.Scrollbar(root, command=tree.yview)
    tree.configure(yscrollcommand=scroll.set)
    scroll.pack(side="right", fill="y")
    tree.pack(fill="both", expand=True)
    for path, key in objects.items():
        parent = "#" + path.rsplit("/", 1)[0] if path else ""
        tree.insert(parent, "end", iid="#" + path, text="#" + path, values=(key,), open=not path)

    def focus_object(row):
        item = "#" + object_at(row)
        if tree.exists(item):
            tree.selection_set(item)
            tree.see(item)
    root.focus_object = focus_object

    def select_line(event):
        if tree.identify_region(event.x, event.y) not in ("tree", "cell"):
            return
        item = tree.identify_row(event.y)
        if item:
            reply(selectLine=paths[item[1:]][0])
            return "break"

    tree.bind("<Double-1>", select_line)

    def submit(mode):
        if tree.selection():
            path = tree.item(tree.selection()[0], "text")
            reply(query="ref:" + path if mode == "ref" else "path:" + path[1:])

    for title, mode in (("Show object", "path"), ("Find references", "ref")):
        ttk.Button(root, text=title, command=lambda m=mode: submit(m)).pack(side="left")
    root.protocol("WM_DELETE_WINDOW", root.withdraw)
    return root


def read_commands():
    for line in sys.stdin:
        commands.put(line)
    commands.put(None)


def unique_fields(pairs):
    result = dict(pairs)
    if len(result) != len(pairs):
        raise ValueError("Editing JSON with duplicate keys is ambiguous.")
    return result


# Locate the changed tokens in the original UTF-8 bytes. Keep untouched
# escapes, high-precision numbers, indentation and separators verbatim.
TOKEN = re.compile(rb'"(?:[^"\\]|\\.)*"|[{}\[\],:]|[^\s{}\[\],:"]+')


def edit_line(cmd):
    with open(cmd["input"], "rb") as source:
        raw = source.read()
    bom = 3 if raw.startswith(b"\xef\xbb\xbf") else 0
    render(json.loads(raw[bom:].decode("utf-8"), object_pairs_hook=unique_fields))
    row = int(cmd["line"])
    if rows[row] != cmd["before"]:
        raise ValueError("The JSON source has changed.")
    if any(c in cmd["after"] for c in "\r\n"):
        raise ValueError("Edit one JSON line at a time.")
    old = TOKEN.findall(rows[row].encode())
    new = TOKEN.findall(cmd["after"].encode())
    if len(old) != len(new) or any(a != b and (a in b"{}[]:," or b in b"{}[]:,")
                                   for a, b in zip(old, new)):
        raise ValueError("Edit keys and scalar values without changing the JSON structure.")
    rows[row] = cmd["after"]
    json.loads("\n".join(rows), object_pairs_hook=unique_fields)
    first = sum(len(TOKEN.findall(rows[i].encode())) for i in range(row))
    tokens = []
    for i, match in enumerate(TOKEN.finditer(raw, bom)):
        if i >= first:
            tokens.append(match)
            if len(tokens) == len(old):
                break
    start, end = tokens[0].start(), tokens[-1].end()
    patch = raw[start:end]
    for match, a, b in reversed(list(zip(tokens, old, new))):
        if a != b:
            patch = patch[:match.start()-start] + b + patch[match.end()-start:]
    json.loads(raw[:start] + patch + raw[end:], object_pairs_hook=unique_fields)
    reply(offset=str(start), before=raw[start:end].hex(), after=patch.hex())


if __name__ == "__main__":
    if sys.argv[1:] == ["--edit-line"]:
        try:
            edit_line(json.load(sys.stdin))
        except Exception as error:
            print(json.dumps({"error": str(error)}))
        sys.exit(0)

    commands = queue.Queue()
    threading.Thread(target=read_commands, daemon=True).start()
    window = filename = None
    while True:
        if window:
            window.update()
        try:
            request = commands.get(timeout=0.04 if window else None)
        except queue.Empty:
            continue
        if request is None:
            break
        try:
            cmd = json.loads(request)
            if filename is None:
                with open(cmd["input"], "rb") as source:
                    render(json.load(source))
                filename = cmd["input"]
            if cmd["mode"] == "gui":
                window = window or explorer()
                window.focus_object(cmd.get("line", 0))
                window.deiconify()
                window.lift()
                continue
            with open(cmd["output"], "w", encoding="utf-8", newline="\n", errors="backslashreplace") as out:
                if cmd["mode"] == "main":
                    for row in rows:
                        print(row, file=out)
                else:
                    for n in matches(cmd["pattern"], cmd.get("matchCase", False),
                                     cmd.get("regex", False), cmd.get("inverse", False)):
                        print(f"{n + 1}:{rows[n]}", file=out)
            reply(ok=True)
        except Exception as error:
            reply(error=str(error))
