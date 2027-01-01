"""Makes docs/API.md and docs/api.json from the headers, so that people and AI agents can look things up in one place.

    python tools/make_api_index.py            writes both files
    python tools/make_api_index.py --check    writes nothing, and fails if they are out of date

Run it after changing a header or an example. --check also looks for names of reylib in AGENTS.md, README.md and the guide
for raylib users that are not in the headers. Needs Python 3.8 or newer, and nothing else.

It does not understand all of C, only the style of the headers in include: one declaration begins on each line, and comments
are above it or behind it. It stops with an error if it finds something with the prefix that it can not read.
"""

import argparse
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
INCLUDE_DIR = ROOT / "include"
MARKDOWN = ROOT / "docs" / "API.md"
JSON = ROOT / "docs" / "api.json"
CHECKED_DOCS = ["AGENTS.md", "README.md", "docs/RAYLIB_TO_REYLIB.md"]

# Only used by other headers
INTERNAL_HEADERS = {"reylib_io_open.h", "reylib_lib_utils.h"}

# The guide says that these do not exist
RLGL_NAMES = {"rlBegin", "rlVertex3f", "rlPushMatrix", "rlRotatef"}

# Enums with more values than this are written without their comments
LONG_ENUM = 60
MAX_EXAMPLES = 3

NAME = re.compile(r"\b(?:rl[A-Z]|RL)\w*")
FUNCTION_NAME = re.compile(r"\b(rl[A-Z]\w*)\s*\(")


class ParseError(Exception):
    pass


def remove_cpp(lines):
    """Takes out what only C++ sees, and the implementation at the end of the reylib_io headers."""
    result = []
    stack = []      # For every open #if: what it is, and if its lines are left out
    for line in lines:
        directive = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b(.*)", line)
        if not directive:
            if not any(skipped for _, skipped in stack):
                result.append(line)
            continue

        word, condition = directive.groups()
        if word in ("if", "ifdef", "ifndef"):
            if re.search(r"defined\(REYLIB_IO_\w+_IMPLEMENTATION\)", condition):
                break
            is_cpp = condition.strip() == "defined(__cplusplus)"
            stack.append(("cpp" if is_cpp else "other", is_cpp))
        elif word == "endif":
            stack.pop()
        elif stack[-1][0] == "cpp":
            stack[-1] = ("cpp", False)      # The #else of C++ is C
    return result


def split_comment(line):
    """The code and the comment behind it. Strings with // in them do not occur in the headers."""
    for begin in ("//", "/*"):
        if begin in line:
            code, comment = line.split(begin, 1)
            return code.rstrip(), clean_comment(comment)
    return line.rstrip(), ""


def clean_comment(text):
    text = text.strip()
    text = re.sub(r"^[/*!<]+\s?", "", text)
    return re.sub(r"\s*\*/$", "", text).rstrip()


def convert_xml(lines):
    """Turns <summary> and <param> comments into plain ones."""
    if not any("<summary>" in line for line in lines):
        return lines
    result = []
    for line in lines:
        param = re.match(r'\s*<param name="(\w+)">(.*?)(</param>)?$', line)
        returns = re.match(r"\s*<returns>(.*?)(</returns>)?$", line)
        if param:
            result.append("%s: %s." % (param.group(1), param.group(2).strip().rstrip(".")))
        elif returns:
            result.append("Returns " + returns.group(1).strip())
        else:
            text = re.sub(r"</?summary>", "", line).strip()
            if text:
                result.append(text.rstrip(".") + ".")
    return result


def parse_header(path):
    """Returns the comment at the top, and a list of blocks. Blocks are separated by empty lines in the header."""
    lines = remove_cpp(path.read_text(encoding="utf-8").splitlines())
    lines = [line for line in lines if not re.match(r"\s*#\s*(pragma|include)\b", line)]

    blocks = [[]]
    comment = []
    i = 0

    def add(kind, name, code, notes=()):
        nonlocal comment
        blocks[-1].append({"kind": kind, "name": name, "code": code, "doc": convert_xml(comment), "notes": list(notes)})
        comment = []

    while i < len(lines):
        line = lines[i]
        text = line.strip()
        where = "%s: %s" % (path.name, text)

        if not text:
            # A comment with nothing under it belongs to what follows in general
            if comment:
                add("comment", None, [])
            if blocks[-1]:
                blocks.append([])
            i += 1
            continue

        if text.startswith("//"):
            comment.append(re.sub(r"^///? ?", "", text))
            i += 1
            continue

        # Types of other libraries, that the headers only need the name of
        if re.match(r"(struct|union)\s+(?!RL)\w+;$", text):
            i += 1
            continue

        define = re.match(r"#\s*define\s+(\w+)(\(.*?\))?\s*(.*)", text)
        if define:
            name, _, value = define.groups()
            code, note = split_comment(text)
            if value and not name.startswith("REYLIB_IO_"):
                add("macro", name, [re.sub(r"\s+", " ", code) + ("    // " + note if note else "")])
            comment = [] if not value else comment
            i += 1
            continue
        if text.startswith("#"):
            raise ParseError("unknown directive in " + where)

        if text.startswith("typedef"):
            body = [line]
            depth = line.count("{") - line.count("}")
            while depth > 0 or not split_comment(body[-1])[0].endswith(";"):
                i += 1
                if i == len(lines):
                    raise ParseError("no end of " + where)
                body.append(lines[i])
                code = split_comment(lines[i])[0]
                depth += code.count("{") - code.count("}")
            i += 1

            indent = len(line) - len(line.lstrip())
            body = [part[indent:].rstrip() if part[:indent].strip() == "" else part.rstrip() for part in body]
            end = split_comment(body[-1])[0]
            pointer = re.search(r"\(\s*\*\s*(\w+)\s*\)", body[0]) if len(body) == 1 else None
            name = pointer.group(1) if pointer else re.search(r"(\w+)\s*;$", end).group(1)
            kind = "enum" if re.match(r"typedef\s+enum", text) else "struct" if "{" in "".join(body) else "type"
            add(kind, name, body)
            continue

        # Everything else has to be a function, perhaps with its body
        function = FUNCTION_NAME.search(split_comment(text)[0])
        if not function:
            raise ParseError("can not read " + where)
        code, note = split_comment(line)
        while not re.search(r"\)\s*(;|\{.*)?$", code):
            i += 1
            more, more_note = split_comment(lines[i])
            code += " " + more.strip()
            note = (note + " " + more_note).strip()

        if "{" in code or (i + 1 < len(lines) and not code.endswith(";") and lines[i + 1].strip() == "{"):
            if "{" not in code:
                i += 1
            depth = (code if "{" in code else lines[i]).count("{") - code.count("}")
            while depth > 0:
                i += 1
                body_line = split_comment(lines[i])[0]
                depth += body_line.count("{") - body_line.count("}")
            code = code.split("{")[0]
        i += 1

        code = re.sub(r"\b(RL_API|static|inline)\s+", "", code).strip().rstrip(";").strip() + ";"
        add("function", function.group(1), [code + ("    // " + note if note else "")], [note] if note else [])

    if comment:
        add("comment", None, [])
    blocks = [block for block in blocks if block]

    # Comments before the first declaration are about the whole header
    top = []
    while blocks and all(item["kind"] == "comment" for item in blocks[0]):
        for item in blocks.pop(0):
            top += ([""] if top else []) + item["doc"]
    return top, blocks


def enum_values(item):
    """The names of the values, without the prefix check so that a strange one is noticed in the result."""
    values = []
    for line in item["code"]:
        match = re.match(r"\s*(RL\w+)\s*(=[^,/]*)?,?\s*(/[/*].*)?$", line)
        if match and match.group(1) != item["name"]:
            values.append(match.group(1))
    return values


def read_headers():
    headers = []
    for path in sorted(INCLUDE_DIR.glob("*.h"), key=lambda p: p.name):
        if path.name in INTERNAL_HEADERS:
            continue
        top, blocks = parse_header(path)
        headers.append({"name": path.name, "top": top, "blocks": blocks})

    # Every name that is declared for programs has to be found, or something in the headers is new to this tool
    for header in headers:
        found = {item["name"] for block in header["blocks"] for item in block}
        text = "\n".join(remove_cpp((INCLUDE_DIR / header["name"]).read_text(encoding="utf-8").splitlines()))
        declared = re.findall(r"^\s*(?:RL_API|static inline)\b[^(\n]*?\b(rl\w+)\s*\(", text, re.M)
        declared += re.findall(r"^\s*typedef (?:struct|enum) (\w+)", text, re.M)
        missing = sorted(set(declared) - found)
        if missing:
            raise ParseError("%s: did not find %s" % (header["name"], ", ".join(missing)))
    return headers


def find_examples():
    """For every function the examples that use it, the shortest ones first."""
    uses = {}
    for path in (ROOT / "examples").rglob("*.c"):
        text = path.read_text(encoding="utf-8")
        for name in set(FUNCTION_NAME.findall(re.sub(r"//.*", "", text))):
            uses.setdefault(name, []).append((text.count("\n"), path.relative_to(ROOT).as_posix()))
    return {name: [path for _, path in sorted(places)[:MAX_EXAMPLES]] for name, places in uses.items()}


def is_optional(header):
    return header["name"].startswith("reylib_io_")


def make_json(headers):
    examples = find_examples()
    entries = []
    for header in headers:
        for block in header["blocks"]:
            above = ""
            for item in block:
                doc = " ".join(item["doc"] + item["notes"])
                if item["kind"] == "comment":
                    above = doc
                    continue
                entry = {"name": item["name"], "kind": item["kind"], "header": header["name"]}
                if item["kind"] == "enum":
                    entry["values"] = enum_values(item)
                elif item["kind"] == "struct":
                    entry["code"] = "\n".join(item["code"])
                else:
                    entry["code"] = item["code"][0].split("    // ")[0]
                if doc:
                    entry["doc"] = doc
                if above and not item["doc"]:
                    entry["commentAbove"] = above
                if item["doc"]:
                    above = " ".join(item["doc"])
                if item["name"] in examples:
                    entry["examples"] = examples[item["name"]]
                entries.append(entry)

    # One entry on each line, so that a text search for a name gives everything about it
    lines = ",\n".join("    " + json.dumps(entry, ensure_ascii=False) for entry in entries)
    about = ("Made by tools/make_api_index.py, do not edit. One entry per line. commentAbove is the comment of an earlier "
             "declaration in the same group, which is often but not always about this one too. Headers that begin with "
             "reylib_io_ are optional and not included by reylib.h.")
    return '{\n  "about": %s,\n  "entries": [\n%s\n  ]\n}\n' % (json.dumps(about), lines)


def write_item(item):
    lines = ["// " + line if line else "//" for line in item["doc"]]
    if item["kind"] == "enum" and len(enum_values(item)) > LONG_ENUM:
        lines.append("enum %s:" % item["name"])
        row = "   "
        for value in enum_values(item):
            if len(row) + len(value) > 130:
                lines.append(row)
                row = "   "
            row += " " + value
        return lines + [row]
    return lines + item["code"]


def make_markdown(headers):
    lines = [
        "# reylib API",
        "",
        "<!-- Made by tools/make_api_index.py, do not edit -->",
        "",
        "Every function, type and constant, as in the headers. `reylib.h` includes all headers except the optional `reylib_io_` ones.",
        "C++ also has overloads that take `const T&` instead of `const T*`, and the operators in `reylib_operators.h`.",
        "[api.json](api.json) has the same for programs, with examples for each function. If you know raylib, read",
        "[RAYLIB_TO_REYLIB.md](RAYLIB_TO_REYLIB.md) first.",
        "",
        "| Header | Functions | Types |",
        "| --- | ---: | ---: |",
    ]
    headers = [header for header in headers if header["blocks"]]
    for header in headers:
        kinds = [item["kind"] for block in header["blocks"] for item in block]
        types = sum(kind in ("struct", "enum", "type") for kind in kinds)
        anchor = header["name"].replace(".", "")
        lines.append("| [%s](#%s)%s | %d | %d |" % (header["name"], anchor, " (optional)" if is_optional(header) else "", kinds.count("function"), types))

    for header in headers:
        lines += ["", "## " + header["name"], "", "```c"]
        if header["top"]:
            lines += ["// " + line if line else "//" for line in header["top"]] + [""]
        for number, block in enumerate(header["blocks"]):
            if number:
                lines.append("")
            for item in block:
                lines += write_item(item)
        lines.append("```")
    return "\n".join(lines) + "\n"


def check_docs():
    """Names in the documents that do not exist. A * or ... at the end stands for any name that begins like that."""
    known = set(RLGL_NAMES)
    for path in list(INCLUDE_DIR.iterdir()) + list((ROOT / "extras").rglob("*.h")):
        known.update(NAME.findall(path.read_text(encoding="utf-8")))

    problems = []
    for name in CHECKED_DOCS:
        path = ROOT / name
        if not path.is_file():
            problems.append("%s is missing" % name)
            continue
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            for match in NAME.finditer(line):
                word = match.group()
                is_start = word.endswith("_") or line[match.end():].startswith(("*", "..."))
                if word not in known and not (is_start and any(other.startswith(word) for other in known)):
                    problems.append("%s:%d: there is no %s in the headers" % (name, number, word))
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check", action="store_true", help="only check that the files are up to date")
    options = parser.parse_args()

    try:
        headers = read_headers()
    except ParseError as error:
        sys.exit("make_api_index.py: %s" % error)
    files = {MARKDOWN: make_markdown(headers), JSON: make_json(headers)}

    if options.check:
        problems = check_docs()
        for path, text in files.items():
            if not path.is_file() or path.read_text(encoding="utf-8") != text:
                problems.append("%s is out of date, run python tools/make_api_index.py" % path.relative_to(ROOT).as_posix())
        for problem in problems:
            print(problem)
        sys.exit(1 if problems else 0)

    MARKDOWN.parent.mkdir(exist_ok=True)
    for path, text in files.items():
        path.write_text(text, encoding="utf-8")
        print("Wrote " + path.relative_to(ROOT).as_posix())


if __name__ == "__main__":
    main()
