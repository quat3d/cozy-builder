#!/usr/bin/env bash
# Downloads (or takes from --from DIR) each entry in scripts/assets.manifest,
# verifies its SHA-256 and puts it under assets/third_party/<id>/: a .zip is
# extracted after every member path is checked; any other file (a texture
# map) is stored as is. Records source, licence and date in
# assets/third_party/LICENSES.md (one row per id).
# Usage: scripts/fetch-assets.sh [--from DIR] [--check] [id...]
#   --from DIR  look for <id>.zip in DIR before downloading
#   --check     validate the manifest only (used by CI); fetches nothing
# Named ids must exist and be fetched, or the script fails.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
manifest=scripts/assets.manifest
out=assets/third_party
licenses="$out/LICENSES.md"
from=""
check=0
wanted=()
while (( $# )); do
    case "$1" in
        --from) from="${2:?--from needs a directory}"; shift 2 ;;
        --check) check=1; shift ;;
        -h|--help) sed -n '2,9p' "$0"; exit 0 ;;
        -*) echo "error: unknown option $1" >&2; exit 2 ;;
        *) wanted+=("$1"); shift ;;
    esac
done

err() { echo "error: $*" >&2; status=1; }

safe_members() {
    local archive="$1" name
    while IFS= read -r name; do
        if [[ -z "$name" || "$name" == /* || "$name" == *\\* || "$name" =~ (^|/)\.\.(/|$) ]]; then
            echo "error: unsafe member path '$name' in $archive" >&2
            return 1
        fi
    done < <(zipinfo -1 "$archive")
    if zipinfo -l "$archive" | awk 'NR > 2 && $1 ~ /^l/ { found = 1 } END { exit !found }'; then
        echo "error: $archive contains symlinks" >&2
        return 1
    fi
}

record_licence() {
    local id="$1" row="$2" tmp
    tmp=$(mktemp "$out/.licenses.XXXXXX")
    if [[ -f "$licenses" ]]; then
        grep -v -F "| $id |" "$licenses" > "$tmp" || true
    else
        printf '# Third-party assets\n\n| id | licence | source | sha256 | fetched |\n|---|---|---|---|---|\n' > "$tmp"
    fi
    printf '%s\n' "$row" >> "$tmp"
    mv "$tmp" "$licenses"
}

status=0
pending=0
declare -A seen=()
declare -A fetched=()
while IFS=$'\t' read -r id licence sha url page; do
    [[ -z "$id" || "$id" == \#* ]] && continue
    if [[ ! "$id" =~ ^[a-z0-9][a-z0-9-]{0,63}$ ]]; then
        err "$manifest: id '$id' must match ^[a-z0-9][a-z0-9-]*\$"; continue
    fi
    if [[ -z "$page" ]]; then
        err "$manifest: '$id' needs 5 tab-separated fields"; continue
    fi
    [[ -n "${seen[$id]:-}" ]] && err "duplicate id $id"
    seen[$id]=1
    [[ "$licence" == "CC0-1.0" ]] || err "$id: only CC0-1.0 assets are allowed"
    if [[ "$sha" == "TBD" ]]; then
        pending=$((pending + 1))
        echo "pending: $id has no pinned SHA-256 yet ($page)"
        continue
    fi
    [[ "$sha" =~ ^[0-9a-f]{64}$ ]] || { err "$id: bad sha256 '$sha'"; continue; }
    [[ "$url" == manual || "$url" == https://* ]] || { err "$id: url must be https:// or manual"; continue; }
    (( check )) && continue
    if (( ${#wanted[@]} )) && [[ ! " ${wanted[*]} " == *" $id "* ]]; then
        continue
    fi

    mkdir -p "$out"
    archive=""
    is_zip=1
    if [[ "$url" == https://* && "$url" != *.zip ]]; then
        is_zip=0
    fi
    if [[ -n "$from" && -f "$from/$id.zip" ]]; then
        archive="$from/$id.zip"
    elif [[ "$url" == https://* ]]; then
        mkdir -p "$out/.downloads"
        archive="$out/.downloads/$id.download"
        curl --fail --location --proto '=https' --retry 4 --silent --show-error -o "$archive" "$url"
    else
        err "$id must be downloaded by hand from $page; pass --from DIR with $id.zip"; continue
    fi
    actual=$(sha256sum "$archive" | cut -d' ' -f1)
    if [[ "$actual" != "$sha" ]]; then
        err "$id: SHA-256 mismatch (expected $sha, got $actual)"; continue
    fi
    staging=$(mktemp -d "$out/.staging.XXXXXX")
    if (( is_zip )); then
        safe_members "$archive" || { rm -rf "$staging"; status=1; continue; }
        if ! unzip -q -o "$archive" -d "$staging"; then
            rm -rf "$staging"
            err "$id: extraction failed"; continue
        fi
    else
        name="${url##*/}"
        if [[ ! "$name" =~ ^[A-Za-z0-9._-]+$ ]]; then
            rm -rf "$staging"
            err "$id: unsafe file name '$name'"; continue
        fi
        cp "$archive" "$staging/$name"
    fi
    rm -rf "${out:?}/${id:?}"
    mv "$staging" "$out/$id"
    record_licence "$id" "$(printf '| %s | %s | %s | `%s` | %s |' "$id" "$licence" "$page" "$sha" "$(date -u +%F)")"
    fetched[$id]=1
    echo "fetched: $id"
done < "$manifest"

for id in "${wanted[@]}"; do
    [[ -n "${fetched[$id]:-}" ]] || err "$id was requested but not fetched (unknown, pending or failed)"
done

echo "manifest: ${#seen[@]} entries, $pending pending a pinned checksum"
exit "$status"
