#!/usr/bin/env python3
"""
Works out what a change affects, so CI only checks that.

    python3 scripts/affected.py <base>    what changed since <base>, such as main
    python3 scripts/affected.py --all     everything

A project is affected when a file in its folder changed, or when a lib file it
uses changed (found by following the #include lines). Changing the build
itself, such as the makefile, affects everything.

Prints three lines, which CI reads as the outputs of a step:
    projects=<folders to build>
    files=<.c files to analyze>
    tests=<true if the unit tests should run>
"""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIB = ROOT / "lib"

# a change to any of these affects every project
BUILD_FILES = ("makefile", "bootstrap.cmake", "linker/", "startup/",
               ".github/workflows/ci.yml", "scripts/affected.py")
TEST_FILES = ("lib/", "tests/")
THIRD_PARTY = LIB / "printf"  # built, but not analyzed

INCLUDE = re.compile(r'^\s*#\s*include\s*["<]([^">]+)[">]', re.MULTILINE)


def includes(file, src):
    """The files in this repo that a file includes directly."""
    for name in INCLUDE.findall(file.read_text(errors="replace")):
        for folder in (file.parent, src / "headers", LIB):
            path = (folder / name).resolve()
            if path.is_file() and path.is_relative_to(ROOT):
                yield path
                break


def needs(files, src, link):
    """
    Every file that the given files need, including themselves. With link,
    a header also brings in the .c file next to it, like the makefile does.
    """
    seen, todo = set(), list(files)
    while todo:
        file = todo.pop()
        if file in seen:
            continue
        seen.add(file)
        todo += includes(file, src)
        if link and file.suffix == ".h" and file.with_suffix(".c").is_file():
            todo.append(file.with_suffix(".c"))
    return seen


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: affected.py <base> | --all")

    everything = sys.argv[1] == "--all"
    changed = []
    if not everything:
        # --no-renames lists both the old and the new name of a moved file
        changed = subprocess.run(
            ["git", "diff", "--name-only", "--no-renames", "-z", sys.argv[1], "--"],
            cwd=ROOT, check=True, text=True, stdout=subprocess.PIPE,
        ).stdout.split("\0")[:-1]
        everything = any(name.startswith(BUILD_FILES) for name in changed)
    changed_paths = {ROOT / name for name in changed}

    projects, files = [], []
    for src in sorted({f.parent for f in ROOT.glob("*/src/*.c")}):
        folder = src.parent.name
        code = sorted(src.rglob("*.c"))
        in_src = any(name.startswith(f"{folder}/src/") for name in changed)
        if everything or in_src or needs(code, src, link=True) & changed_paths:
            projects.append(folder)
        files += [f for f in code if everything or needs([f], src, link=False) & changed_paths]

    for f in sorted(LIB.glob("*/*.c")):
        if f.parent != THIRD_PARTY and (everything or needs([f], LIB, link=False) & changed_paths):
            files.append(f)

    names = [str(f.relative_to(ROOT)) for f in files]
    for name in projects + names:
        if not re.fullmatch(r"[\w./-]+", name):  # CI splits these on spaces
            sys.exit(f"error: '{name}' has a space or symbol in its name")

    tests = everything or any(name.startswith(TEST_FILES) for name in changed)
    print("projects=" + " ".join(projects))
    print("files=" + " ".join(names))
    print("tests=" + str(tests).lower())


if __name__ == "__main__":
    main()
