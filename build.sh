#!/usr/bin/env bash
# Build the standalone Atelier and its text portfolio to .build/site.
# The engine is looked for in $DESSENDRE, then in a sibling directory (../dessendre), then in ./engine.
set -euo pipefail
cd "$(dirname "$0")"
for e in "${DESSENDRE:-}" "$PWD/../dessendre" "$PWD/engine"; do
  if [ -n "$e" ] && [ -f "$e/tools/build.sh" ]; then
    "$e/tools/build.sh" "$PWD" "$@"
    rm -rf .build/portfolio .build/site
    python3 tools/publish_portfolio.py --output .build/portfolio
    "$e/tools/export.sh" "$PWD" "$PWD/.build/site"
    cp -R .build/portfolio/. .build/site/
    python3 tools/check_portfolio.py .build/site --require-world
    echo "  serve Atelier: python3 -m http.server 8099 --directory .build/site"
    exit 0
  fi
done
echo "Dessendre not found: set DESSENDRE=/path/to/dessendre" >&2; exit 1
