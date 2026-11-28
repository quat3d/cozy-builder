#!/usr/bin/env bash
# Downloads (or takes from --from DIR) each archive in scripts/assets.manifest,
# verifies its SHA-256, extracts it under assets/third_party/<id>/ and records
# source, licence and date in assets/third_party/LICENSES.md.
# Usage: scripts/fetch-assets.sh [--from DIR] [--check] [id...]
#   --from DIR  look for <id>.zip in DIR before downloading
#   --check     validate the manifest only (used by CI); fetches nothing
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
manifest=scripts/assets.manifest
out=assets/third_party
from=""
check=0
wanted=()
while (( $# )); do
    case "$1" in
        --from) from="$2"; shift 2 ;;
        --check) check=1; shift ;;
        -h|--help) sed -n '2,8p' "$0"; exit 0 ;;
        *) wanted+=("$1"); shift ;;
    esac
done

status=0
pending=0
declare -A seen=()
while IFS=$'\t' read -r id licence sha url page; do
    [[ -z "$id" || "$id" == \#* ]] && continue
    if [[ -z "$page" ]]; then
        echo "error: $manifest: '$id' needs 5 tab-separated fields" >&2; status=1; continue
    fi
    [[ -n "${seen[$id]:-}" ]] && { echo "error: duplicate id $id" >&2; status=1; }
    seen[$id]=1
    [[ "$licence" == "CC0-1.0" ]] || { echo "error: $id: only CC0-1.0 assets are allowed" >&2; status=1; }
    if [[ "$sha" == "TBD" ]]; then
        pending=$((pending + 1))
        echo "pending: $id has no pinned SHA-256 yet ($page)"
        continue
    fi
    [[ "$sha" =~ ^[0-9a-f]{64}$ ]] || { echo "error: $id: bad sha256 '$sha'" >&2; status=1; continue; }
    (( check )) && continue
    if (( ${#wanted[@]} )) && [[ ! " ${wanted[*]} " == *" $id "* ]]; then
        continue
    fi

    archive=""
    if [[ -n "$from" && -f "$from/$id.zip" ]]; then
        archive="$from/$id.zip"
    elif [[ "$url" == https://* ]]; then
        mkdir -p "$out/.downloads"
        archive="$out/.downloads/$id.zip"
        curl --fail --location --proto '=https' --silent --show-error -o "$archive" "$url"
    else
        echo "error: $id must be downloaded by hand from $page; pass --from DIR with $id.zip" >&2
        status=1; continue
    fi
    actual=$(sha256sum "$archive" | cut -d' ' -f1)
    if [[ "$actual" != "$sha" ]]; then
        echo "error: $id: SHA-256 mismatch (expected $sha, got $actual)" >&2
        status=1; continue
    fi
    rm -rf "${out:?}/$id"
    mkdir -p "$out/$id"
    unzip -q "$archive" -d "$out/$id"
    if [[ ! -f "$out/LICENSES.md" ]]; then
        printf '# Third-party assets\n\n| id | licence | source | sha256 | fetched |\n|---|---|---|---|---|\n' \
            > "$out/LICENSES.md"
    fi
    printf '| %s | %s | %s | `%s` | %s |\n' "$id" "$licence" "$page" "$sha" "$(date -u +%F)" \
        >> "$out/LICENSES.md"
    echo "fetched: $id"
done < "$manifest"

echo "manifest: ${#seen[@]} entries, $pending pending a pinned checksum"
exit "$status"
