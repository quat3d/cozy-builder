#!/usr/bin/env bash
# Pins a quat-3d SDK release in engine.lock (docs/sdk-bump.md).
#
#   scripts/sdk-bump.sh <version> [--from <dir>] [--diff <file>]
#     Downloads the three SDK archives of release v<version> (or takes them
#     from <dir>), hashes them, requires the hashes to equal the release's
#     asset digests from the GitHub API, and rewrites engine.lock. With
#     --diff, writes the unified diff of the installed engine headers
#     (include/engine, Linux archive) from the old pin to the new one: the
#     list of spellings to check in src/cozy/engine_api.hpp.
#   scripts/sdk-bump.sh --verify
#     Checks engine.lock against the pinned release's asset digests (CI).
#
# GITHUB_TOKEN or GH_TOKEN, when set, authenticates the API call (the
# release is public, so it is optional). SDK_BUMP_RELEASE_JSON=<file> reads
# the release JSON from a file instead (offline runs, the script's tests).
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
repo=tomerab1/quat-3d
oses=(linux-x64 windows-x64 macos-arm64)

usage() { sed -n '4,16p' "$0" | sed 's/^# \{0,1\}//' >&2; exit 2; }
ext_of() { [ "$1" = windows-x64 ] && echo zip || echo tar.gz; }
sha256_of() {
  if command -v sha256sum >/dev/null; then sha256sum "$1" | cut -d' ' -f1
  else shasum -a 256 "$1" | cut -d' ' -f1; fi
}

# Prints "<asset name> <sha256>" per asset of release v<version>.
release_digests() {
  local version=$1 auth=()
  local token="${GITHUB_TOKEN:-${GH_TOKEN:-}}"
  [ -n "$token" ] && auth=(-H "Authorization: Bearer $token")
  {
    if [ -n "${SDK_BUMP_RELEASE_JSON:-}" ]; then
      cat "$SDK_BUMP_RELEASE_JSON"
    else
      curl --fail --location --proto '=https' --retry 4 --retry-all-errors --silent --show-error \
        -H "Accept: application/vnd.github+json" ${auth[@]+"${auth[@]}"} \
        "https://api.github.com/repos/$repo/releases/tags/v$version"
    fi
  } | python3 -I -c '
import json, re, sys
release = json.load(sys.stdin)
for asset in release.get("assets", []):
    digest = asset.get("digest") or ""
    if re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
        print(asset["name"], digest[len("sha256:"):])
'
}

digest_for() { awk -v n="$2" '$1 == n { print $2 }' <<<"$1"; }

if [ "${1:-}" = --verify ]; then
  [ $# -eq 1 ] || usage
  version="$(scripts/engine-lock.sh version)"
  [ -n "$version" ] || { echo "error: engine.lock pins no version" >&2; exit 1; }
  digests="$(release_digests "$version")"
  status=0
  for os in "${oses[@]}"; do
    name="quat3d-sdk-v${version}-${os}.$(ext_of "$os")"
    pinned="$(scripts/engine-lock.sh "sha256_${os//-/_}")"
    published="$(digest_for "$digests" "$name")"
    if [ -z "$published" ]; then
      echo "error: release v$version has no digest for $name" >&2; status=1
    elif [ "$published" != "$pinned" ]; then
      echo "error: $name: engine.lock pins $pinned, the release says $published" >&2; status=1
    else
      echo "ok: $name $pinned"
    fi
  done
  exit "$status"
fi

version="${1:-}"
[[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || usage
shift
from=""
diff_out=""
while [ $# -gt 0 ]; do
  [ $# -ge 2 ] || usage
  case "$1" in
    --from) from=$2 ;;
    --diff) diff_out=$2 ;;
    *) usage ;;
  esac
  shift 2
done

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
digests="$(release_digests "$version")"
declare -A sums=()
for os in "${oses[@]}"; do
  name="quat3d-sdk-v${version}-${os}.$(ext_of "$os")"
  if [ -n "$from" ]; then
    cp "$from/$name" "$tmp/$name"
  else
    curl --fail --location --proto '=https' --retry 4 --retry-all-errors --silent --show-error \
      -o "$tmp/$name" "https://github.com/$repo/releases/download/v${version}/${name}"
  fi
  sums[$os]="$(sha256_of "$tmp/$name")"
  published="$(digest_for "$digests" "$name")"
  if [ "${sums[$os]}" != "$published" ]; then
    echo "error: $name hashes to ${sums[$os]}, the release says '${published:-none}'" >&2
    exit 1
  fi
  echo "verified: $name ${sums[$os]}"
done

old_version="$(scripts/engine-lock.sh version)"
if [ -n "$diff_out" ]; then
  python3 -I scripts/safe_extract.py "$tmp/quat3d-sdk-v${version}-linux-x64.tar.gz" "$tmp/new"
  mkdir -p "$tmp/old/include/engine"
  if [ -n "$old_version" ]; then
    scripts/sdk-fetch.sh linux-x64 "$tmp/old-sdk" >/dev/null
    cp -R "$tmp/old-sdk/include/engine/." "$tmp/old/include/engine/"
  fi
  (cd "$tmp" && diff -ruN "old/include/engine" "new/include/engine") > "$diff_out" || true
  echo "header diff v${old_version:-none} -> v$version: $diff_out ($(grep -c '^diff ' "$diff_out" || true) files)"
  if grep -q 'function(quat_add_game_module' "$tmp/new/lib/cmake/quat3d/"*.cmake 2>/dev/null; then
    echo "note: v$version defines quat_add_game_module() (G17.1): the native module builds"
  fi
fi

{
  sed -n '/^#/p' engine.lock
  printf 'version = "%s"\n' "$version"
  for os in "${oses[@]}"; do
    printf 'sha256_%s = "%s"\n' "${os//-/_}" "${sums[$os]}"
  done
} > "$tmp/engine.lock"
mv "$tmp/engine.lock" engine.lock
echo "engine.lock: v${old_version:-none} -> v$version"
echo "next: fix spellings in src/cozy/engine_api.hpp, build with the new SDK (README), open the PR"
