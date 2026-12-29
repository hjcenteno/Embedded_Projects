#!/usr/bin/env bash
# Prints one line per project for the VS Code dropdown: value|label|description
# A project is any top-level folder <name>/ that contains src/<name>.c, which
# is what `make <name>` builds into <name>/bin/<name>.elf.
cd "$(dirname "$0")/.." || exit 1
for dir in */; do
  name=${dir%/}
  [ -f "$name/src/$name.c" ] && echo "$name|$name|$name/src/$name.c"
done
exit 0
 