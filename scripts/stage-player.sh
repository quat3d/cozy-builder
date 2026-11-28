#!/usr/bin/env bash
# Windows only: stages the SDK's quat-player executables with every DLL they
# import, transitively, from the SDK's bin/ and deps/bin/, so quat-pack (which
# ships the DLLs next to --player) builds a complete package. Prints the
# staged quat-player.exe path.
#
# Works around quat-3d v0.1.0's SDK layout: bin/ carries GameNetworkingSockets
# and ktx DLLs but not libcrypto-3-x64.dll and zstd.dll, which they import
# (deps/bin/ has them). Remove once the SDK's bin/ is complete (engine ask in
# docs/STATUS.md).
#
#   scripts/stage-player.sh <sdk> <dest>    (Git Bash, inside an MSVC environment)
set -euo pipefail
sdk="${1:?usage: stage-player.sh <sdk> <dest>}"
dest="${2:?usage: stage-player.sh <sdk> <dest>}"
command -v dumpbin >/dev/null || { echo "error: dumpbin not found (MSVC environment)" >&2; exit 2; }
mkdir -p "$dest"
cp "$sdk"/bin/quat-player.exe "$sdk"/bin/quat-player-shipping.exe "$dest/"
cp "$sdk"/bin/*.dll "$dest/"

imports() {
  (cd "$(dirname "$1")" && dumpbin //nologo //dependents "$(basename "$1")") | tr -d '\r' |
    awk 'NF == 1 && /\.[Dd][Ll][Ll]$/ { print $1 }'
}

queue=("$dest"/*.exe "$dest"/*.dll)
while [ ${#queue[@]} -gt 0 ]; do
  bin="${queue[0]}"
  queue=("${queue[@]:1}")
  while read -r dll; do
    [ -f "$dest/$dll" ] && continue
    if [ -f "$sdk/deps/bin/$dll" ]; then
      cp "$sdk/deps/bin/$dll" "$dest/"
      echo "staged $dll (imported by $(basename "$bin"))" >&2
      queue+=("$dest/$dll")
    fi
  done < <(imports "$bin")
done
printf '%s\n' "$dest/quat-player.exe"
