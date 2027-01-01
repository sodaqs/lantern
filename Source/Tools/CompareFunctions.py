"""Checks that moving code between files has changed none of it.

Usage: python Source/Tools/CompareFunctions.py <revision> [--renames <file>]

Compares every function, type, variable and macro under Source/ in <revision> with the working tree's, wherever they are now, and ends
with 1 when one is gone, new or different. The comment over a definition, and the #if it is in, belong to it. Prototypes, structs named
ahead and #include lines follow the files, so they are left out of it, as is the way up in an #embed's path. Each line of the --renames
file is an old name and its new one.
"""
import argparse
import collections
import difflib
import io
import os
import re
import subprocess
import sys
import tarfile

LEFT_OUT = ("Lib/", "Meta/", "Linux/Protocols/")
TOKEN = re.compile(r'''//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|[{}();=]|\n|[^\S\n]+|[^\s{}();="'/]+|.''', re.S)


def wanted(path):
    return path.endswith((".c", ".h")) and not path.startswith(LEFT_OUT)


def working_files(root):
    for folder, _, names in os.walk(root):
        for name in names:
            path = os.path.relpath(os.path.join(folder, name), root).replace("\\", "/")
            if wanted(path):
                with open(os.path.join(root, path), encoding="utf-8", newline=None) as file:
                    yield path, file.read()


def revision_files(repository, revision):
    archive = subprocess.run(["git", "-C", repository, "archive", revision, "Source"], capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        for member in tar.getmembers():
            path = member.name.removeprefix("Source/")
            if member.isfile() and wanted(path):
                yield path, tar.extractfile(member).read().decode("utf-8").replace("\r\n", "\n")


def name_of(code):
    """What a definition at the top level is, and its name."""
    macro = re.match(r"\s*#\s*define\s+(\w+)", code)
    if macro:
        return "macro", macro.group(1)
    head = code.split("{", 1)[0]
    called = re.search(r"(\w+)\s*\(", head)
    if code.rstrip().endswith("}") and called and "=" not in head:
        return "function", called.group(1)
    if re.match(r"\s*(function|extern|static)\b", code) and called and "{" not in code and "=" not in head:
        return "prototype", called.group(1)
    ahead = re.match(r"\s*typedef\s+struct\s+(\w+)\s+\1\s*;", code)
    if ahead:
        return "prototype", ahead.group(1)
    if re.match(r"\s*typedef\b", code):
        pointer = re.search(r"\(\s*\*?\s*(\w+)\s*\)\s*\(", code)
        names = re.findall(r"\w+", re.sub(r"\([^()]*\)\s*;\s*$", ";", code.rsplit("}", 1)[-1]))
        return "type", pointer.group(1) if pointer and "{" not in code else names[-1] if names else code.strip()
    tagged = re.match(r"\s*(?:struct|enum|union)\s+(\w+)\s*(?:\{|;)", code)
    if tagged:
        return "type", tagged.group(1)
    names = re.findall(r"\w+", re.sub(r"\[[^\]]*\]", "", head.split("=", 1)[0]))
    return "variable", names[-1] if names else code.strip()


def definitions(path, text):
    """Each definition at the top level of a file: what it is, its name, the #if it is in and its text with the comment over it."""
    conditions, item, code, depth = [], [], [], 0
    def done():
        nonlocal item, code
        if "".join(code).strip():
            kind, name = name_of("".join(code))
            found.append((kind, name, tuple(conditions), "".join(item).strip("\n") + "\n", path))
        item, code = [], []
    found, position = [], 0
    while position < len(text):
        start = text.rfind("\n", 0, position) + 1
        if text[position] == "#" and not text[start:position].strip():
            end = position
            while True:
                end = text.find("\n", end)
                if end < 0:
                    end = len(text)
                    break
                if text[end - 1] != "\\":
                    break
                end += 1
            line = text[position:end]
            word = re.match(r"#\s*(\w+)", line)
            word = word.group(1) if word else ""
            if depth or "".join(code).strip():
                item.append(line)
                code.append(" ")
            elif word in ("if", "ifdef", "ifndef"):
                conditions.append(line)
            elif word in ("elif", "else") and conditions:
                conditions[-1] += " " + line
            elif word == "endif" and conditions:
                conditions.pop()
            elif word == "define":
                item.append(line)
                code.append(line)
                done()
            elif word not in ("include", "pragma"):
                found.append(("directive", line, tuple(conditions), line, path))
            else:
                item, code = [], []
            position = end
            continue
        token = TOKEN.match(text, position).group(0)
        position += len(token)
        if token == "\n" and not depth and not "".join(code).strip() and item and item[-1] == "\n":
            item = []  # a comment with a blank line under it is about the file
            continue
        item.append(token)
        if not token.startswith(("//", "/*")):
            code.append(token)
        if token == "{":
            depth += 1
        elif token == "}":
            depth -= 1
            if depth < 0:
                sys.exit(f"{path}: more braces closed than opened")
            if not depth and name_of("".join(code))[0] == "function":
                done()
        elif token == ";" and not depth:
            rest = re.match(r"[^\S\n]*//[^\n]*", text[position:])  # a comment after it on its line
            if rest:
                item.append(rest.group(0))
                position += rest.end()
            done()
    if depth:
        sys.exit(f"{path}: a brace is left open")
    return found


def gather(files, renames):
    result, prototypes = collections.defaultdict(list), 0
    pattern = re.compile(r"\b(" + "|".join(map(re.escape, renames)) + r")\b") if renames else None
    for path, text in files:
        if pattern:
            text = pattern.sub(lambda match: renames[match.group(1)], text)
        text = re.sub(r'(#embed ")(?:\.\./)+', r"\1", text)
        for kind, name, conditions, body, where in definitions(path, text):
            if kind == "prototype":
                prototypes += 1
            else:
                result[kind, name].append((conditions, body, where))
    return result, prototypes


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("revision")
    parser.add_argument("--renames", help="a file with an old name and its new one on each line")
    options = parser.parse_args()
    sys.stdout.reconfigure(encoding="utf-8")
    source = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    renames = {}
    if options.renames:
        with open(options.renames, encoding="utf-8") as file:
            renames = dict(line.split() for line in file if line.strip())
    before, before_prototypes = gather(revision_files(os.path.dirname(source), options.revision), renames)
    after, after_prototypes = gather(working_files(source), {})
    wrong, moved = 0, 0
    for key in sorted(before.keys() | after.keys()):
        old, new = list(before.get(key, [])), list(after.get(key, []))
        for one in list(old):
            same = next((other for other in new if other[:2] == one[:2]), None)
            if same:
                moved += same[2] != one[2]
                old.remove(one)
                new.remove(same)
        for one, other in zip(list(old), list(new)):
            wrong += 1
            print(f"different: {key[0]} {key[1]}, {one[2]} -> {other[2]}")
            if one[0] != other[0]:
                print(f"  it was in {' / '.join(one[0]) or 'no #if'} and is in {' / '.join(other[0]) or 'no #if'}")
            for line in list(difflib.unified_diff(one[1].split("\n"), other[1].split("\n"), lineterm="", n=1))[2:22]:
                print("  " + line)
        for one in old[len(new):]:
            wrong += 1
            print(f"gone: {key[0]} {key[1]}, from {one[2]}")
        for other in new[len(old):]:
            wrong += 1
            print(f"new: {key[0]} {key[1]}, in {other[2]}")
    counts = collections.Counter()
    for (kind, _), found in after.items():
        counts[kind] += len(found)
    print(f"{counts['function']} functions, {counts['type']} types, {counts['variable']} variables and {counts['macro']} macros; "
          f"{moved} in another file; {after_prototypes} prototypes, {before_prototypes} before")
    print(f"{wrong} changed" if wrong else "None of it changed")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
