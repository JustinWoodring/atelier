#!/usr/bin/env bash
# lint.sh — the house's spatial audit with Dessendre: shimmering faces, props in walls or in each other, props off
# the floor, colliders that miss their prop, seats that look the wrong way. --plan draws each room top-down.
set -euo pipefail
cd "$(dirname "$0")"
for e in "${DESSENDRE:-}" "$PWD/../dessendre" "$PWD/engine"; do
  if [ -n "$e" ] && [ -f "$e/tools/lint.sh" ]; then exec "$e/tools/lint.sh" "$PWD" "$@"; fi
done
echo "Dessendre not found: set DESSENDRE=/path/to/dessendre" >&2; exit 1
