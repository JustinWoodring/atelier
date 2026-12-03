#!/usr/bin/env bash
# fetch_assets.sh — re-source every visual asset for the Atelier from CC0 / public-domain sources:
# architecture textures (Poly Haven 2k), prop textures (Poly Haven 1k), the night sky,
# public-domain paintings, and assets/SOURCES.md. Idempotent: complete files are skipped,
# missing or damaged ones are refetched. The work lives in tools/fetch_assets.py.
set -euo pipefail
cd "$(dirname "$0")/.."

PY="$(command -v python3 || true)"
[[ -n "$PY" ]] && "$PY" -c 'import PIL' 2>/dev/null || PY=/opt/miniconda3/bin/python3
exec "$PY" tools/fetch_assets.py "$@"
