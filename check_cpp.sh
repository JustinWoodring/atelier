#!/usr/bin/env bash
# Uses the same Dessendre checkout as build.sh and lint.sh.
set -euo pipefail
cd "$(dirname "$0")"
for engine in "${DESSENDRE:-}" "$PWD/../dessendre" "$PWD/engine"; do
    if [[ -n "$engine" && -f "$engine/tools/build.sh" ]]; then
        exec "$engine/tools/check_cpp.sh" "$PWD" src/content.cpp src/dessendre_world.cpp
    fi
done
echo "Dessendre not found: set DESSENDRE=/path/to/dessendre" >&2
exit 1
