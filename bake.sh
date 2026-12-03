#!/usr/bin/env bash
# bake.sh — re-bakes the house's light with Dessendre (after changing geometry, furniture or the rig)
set -euo pipefail
cd "$(dirname "$0")"
for e in "${DESSENDRE:-}" "$PWD/../dessendre" "$PWD/engine"; do
  if [ -n "$e" ] && [ -f "$e/tools/bake.sh" ]; then exec "$e/tools/bake.sh" "$PWD"; fi
done
echo "Dessendre not found: set DESSENDRE=/path/to/dessendre" >&2; exit 1
