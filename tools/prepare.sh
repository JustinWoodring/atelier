#!/usr/bin/env bash
# Typeset the Salon documents and labels from the Atelier's own content sources.
set -euo pipefail
cd "$(dirname "$0")/.."
manifest=assets/docs/manifest.json
if [[ ! -f $manifest || tools/make_documents.py -nt $manifest ]] ||
   [[ portfolio/static/resume.pdf -nt $manifest ]] ||
   [[ -n $(find content/honours content/camp content/exhibits content/journals/research/QATTACK_Poster -type f \( -name '*.md' -o -name '*.pdf' \) -newer "$manifest" -print -quit) ]]; then
    python3 tools/make_documents.py
fi
bash tools/build_rune.sh
