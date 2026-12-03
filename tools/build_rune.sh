#!/usr/bin/env bash
# Lua ships as an independently requested worker; the main game never loads it at boot.
set -euo pipefail
cd "$(dirname "$0")/.."
version=5.4.9
archive=vendor/lua-$version.tar.gz
out=assets/runework/worker.js
if [[ -f "$out" && "$out" -nt "$archive" && "$out" -nt vendor/LUA-LICENSE && "$out" -nt tools/rune/runtime.c && "$out" -nt tools/rune/worker.js && "$out" -nt "$0" ]]; then exit 0; fi
printf '%s  %s\n' 2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6 "$archive" | shasum -a 256 -c -
mkdir -p .build/rune assets/runework
tar -xzf "$archive" -C .build/rune
lua=.build/rune/lua-$version/src
# Never compile the Lua CLI, package loader, io, os, debug, or the all-libraries initializer.
core=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio)
libs=(lauxlib lbaselib lcorolib lmathlib lstrlib ltablib lutf8lib)
sources=()
for part in "${core[@]}" "${libs[@]}"; do sources+=("$lua/$part.c"); done
emcc -O2 --no-entry -I"$lua" tools/rune/runtime.c "${sources[@]}" \
  -sENVIRONMENT=worker -sMODULARIZE=1 -sEXPORT_NAME=createRuneLua -sSINGLE_FILE=1 -sFILESYSTEM=0 \
  -sINITIAL_MEMORY=16777216 -sABORTING_MALLOC=0 -sEXPORTED_RUNTIME_METHODS=HEAPU8 \
  -sEXPORTED_FUNCTIONS=_rune_init,_rune_input,_rune_run,_rune_output,_rune_output_size \
  -o .build/rune/runtime.js
{ printf '/*!\n'; cat vendor/LUA-LICENSE; printf '*/\n'; cat .build/rune/runtime.js tools/rune/worker.js; } > .build/rune/worker.js
mv .build/rune/worker.js "$out"
