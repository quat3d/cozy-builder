#!/usr/bin/env bash
# Downloads the quat-3d SDK that engine.lock pins for one OS, verifies its
# SHA-256 against engine.lock, and unpacks it into <dest> (which must not
# exist). Prints <dest>. Nothing from the archive runs before the check.
#
#   scripts/sdk-fetch.sh <linux-x64|windows-x64|macos-arm64|host> <dest> [--from <dir>]
#     --from <dir>  take quat3d-sdk-v<version>-<os>.* from <dir> instead of downloading
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
os="${1:?usage: sdk-fetch.sh <os|host> <dest> [--from <dir>]}"
dest="${2:?usage: sdk-fetch.sh <os|host> <dest> [--from <dir>]}"
from=""
if [ $# -ge 3 ]; then
  [ "$3" = --from ] && [ $# -eq 4 ] || { echo "error: unknown arguments: ${*:3}" >&2; exit 2; }
  from="$4"
fi
if [ "$os" = host ]; then
  case "$(uname -s)" in
    Linux) os=linux-x64 ;;
    Darwin) os=macos-arm64 ;;
    MINGW*|MSYS*|CYGWIN*) os=windows-x64 ;;
    *) echo "error: no SDK for $(uname -s)" >&2; exit 2 ;;
  esac
fi
case "$os" in
  linux-x64|macos-arm64) ext=tar.gz ;;
  windows-x64) ext=zip ;;
  *) echo "error: unknown OS '$os'" >&2; exit 2 ;;
esac

version="$(scripts/engine-lock.sh version)"
sha="$(scripts/engine-lock.sh "sha256_${os//-/_}")"
[ -n "$version" ] && [ -n "$sha" ] || { echo "error: engine.lock pins no SDK for $os" >&2; exit 1; }
archive_name="quat3d-sdk-v${version}-${os}.${ext}"

sha256_of() {
  if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -d' ' -f1
  else shasum -a 256 "$1" | cut -d' ' -f1; fi
}

# Windows runners' python3 may be the Store alias; python is the real one.
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) python=python ;;
  *) python=python3 ;;
esac
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
if [ -n "$from" ]; then
  cp "$from/$archive_name" "$tmp/$archive_name"
else
  curl --fail --location --proto '=https' --tlsv1.2 --retry 4 --retry-all-errors \
    --silent --show-error -o "$tmp/$archive_name" \
    "https://github.com/tomerab1/quat-3d/releases/download/v${version}/${archive_name}"
fi
actual="$(sha256_of "$tmp/$archive_name")"
if [ "$actual" != "$sha" ]; then
  echo "error: $archive_name: SHA-256 $actual, engine.lock pins $sha" >&2
  exit 1
fi
echo "verified: $archive_name ($sha)" >&2
"$python" -I scripts/safe_extract.py "$tmp/$archive_name" "$dest" >&2
printf '%s\n' "$(cd "$dest" && pwd)"
