#!/usr/bin/env bash
# Windows only: stages a game player (cozy-builder.exe, from quat_add_game)
# and its "-shipping" sibling with every DLL they import, transitively, from
# the player's own directory and the SDK's bin/ and deps/bin/, so quat-pack
# (which ships the DLLs next to --player) builds a complete package. Prints
# the staged player's path.
#
# Works around quat-3d#172: the SDK's bin/ carries GameNetworkingSockets and
# ktx DLLs without libcrypto-3-x64.dll and zstd.dll, which they import (only
# deps/bin/ has them). A player that quat_add_game() builds gets every
# deps/bin DLL copied next to it, so this mostly checks the closure; it fills
# any gap from the SDK. Remove once #172 ships in a pinned SDK.
#
#   scripts/stage-player.sh <sdk> <player.exe> <dest>   (Git Bash, MSVC environment)
set -euo pipefail
sdk="${1:?usage: stage-player.sh <sdk> <player.exe> <dest>}"
player="${2:?usage: stage-player.sh <sdk> <player.exe> <dest>}"
dest="${3:?usage: stage-player.sh <sdk> <player.exe> <dest>}"
command -v dumpbin >/dev/null || { echo "error: dumpbin not found (MSVC environment)" >&2; exit 2; }
[ -f "$player" ] || { echo "error: $player not found" >&2; exit 2; }
from="$(dirname "$player")"
name="$(basename "$player" .exe)"
mkdir -p "$dest"
cp "$player" "$dest/"
[ -f "$from/$name-shipping.exe" ] && cp "$from/$name-shipping.exe" "$dest/"

imports() {
  (cd "$(dirname "$1")" && dumpbin //nologo //dependents "$(basename "$1")") | tr -d '\r' |
    awk 'NF == 1 && /\.[Dd][Ll][Ll]$/ { print $1 }'
}

queue=("$dest"/*.exe)
while [ ${#queue[@]} -gt 0 ]; do
  bin="${queue[0]}"
  queue=("${queue[@]:1}")
  while read -r dll; do
    [ -f "$dest/$dll" ] && continue
    for dir in "$from" "$sdk/bin" "$sdk/deps/bin"; do
      if [ -f "$dir/$dll" ]; then
        cp "$dir/$dll" "$dest/"
        [ "$dir" = "$from" ] || echo "staged $dll from $dir (imported by $(basename "$bin"))" >&2
        queue+=("$dest/$dll")
        break
      fi
    done
  done < <(imports "$bin")
done
printf '%s\n' "$dest/$name.exe"
