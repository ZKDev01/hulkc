#!/usr/bin/env bash
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR" || exit 1

for file in *.hulk; do
    [ -f "$file" ] || continue
    echo ">>> Running: $file"
    ../../../build/hulkc.exe "$file" --run
done
