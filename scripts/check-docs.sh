#!/usr/bin/env bash
# Checks that relative links in tracked Markdown files resolve, and that the
# required docs exist. Heading anchors and external URLs are not checked;
# docs/engine-ref/ holds verbatim engine snapshots whose links are engine-relative.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
status=0
for required in README.md CLAUDE.md ROADMAP.md docs/design.md docs/STATUS.md docs/reading.md assets/README.md; do
    [[ -f "$required" ]] || { echo "error: missing $required" >&2; status=1; }
done
while IFS= read -r md; do
    dir=$(dirname "$md")
    while IFS= read -r target; do
        path="${target%%#*}"
        [[ -z "$path" ]] && continue
        case "$path" in http://*|https://*|mailto:*) continue ;; esac
        if [[ ! -e "$dir/$path" ]]; then
            echo "error: $md: broken link ($target)" >&2
            status=1
        fi
    done < <(grep -oE '\]\([^)[:space:]]+\)' "$md" | sed -E 's/^\]\((.*)\)$/\1/')
done < <(git ls-files '*.md' | grep -v '^docs/engine-ref/')
(( status == 0 )) && echo "docs: links resolve"
exit "$status"
