#!/usr/bin/env bash
# Enforces CLAUDE.md rules that a compiler cannot: the SDK-only include
# boundary, no exceptions, no ImGui, and file size limits.
#
# Engine includes are an allowlist: every #include of engine/... must name a
# header matching scripts/sdk-headers.allow (the design §3.4 stable set plus
# commented exceptions), and only src/cozy/engine_*.hpp may include one.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
status=0
fail() { echo "error: $*" >&2; status=1; }

mapfile -t sources < <(git ls-files 'src/*' 'tests/*' | grep -E '\.(cpp|hpp|h|cc)$' || true)
mapfile -t allowed < <(grep -vE '^\s*(#|$)' scripts/sdk-headers.allow 2>/dev/null || true)
(( ${#allowed[@]} )) || fail "scripts/sdk-headers.allow is missing or empty"

engine_header_allowed() {
    local header="$1" glob
    for glob in "${allowed[@]}"; do
        # shellcheck disable=SC2053 # the right side is a glob on purpose
        [[ "$header" == $glob ]] && return 0
    done
    return 1
}

for f in "${sources[@]}"; do
    if grep -nE '#\s*include\s*[<"](\.\./)*(src|quat-3d|quat3d)/' "$f"; then
        fail "$f: includes an engine source path; use installed <engine/...> headers only"
    fi
    if grep -nE '#\s*include\s*[<"](/|[A-Za-z]:|[^>"]*\.\./)' "$f"; then
        fail "$f: absolute or '..' include paths are not allowed"
    fi
    while IFS= read -r header; do
        if [[ "$f" != src/cozy/engine_*.hpp ]]; then
            fail "$f: includes <$header>; engine headers are included only by src/cozy/engine_*.hpp"
        elif ! engine_header_allowed "$header"; then
            fail "$f: <$header> is not in the stable set (scripts/sdk-headers.allow, design §3.4)"
        fi
    done < <(sed -nE 's@^\s*#\s*include\s*[<"](engine/[^>"]*)[>"].*@\1@p' "$f")
    if grep -nE '#\s*include\s*[<"](imgui|ImGuizmo)' "$f"; then
        fail "$f: games never include ImGui"
    fi
    if grep -nE '(^|[^_[:alnum:]])(throw|try|catch)([^_[:alnum:]]|$)' "$f" | grep -vE '^\s*[0-9]+:\s*//'; then
        fail "$f: exceptions are not used (std::expected instead)"
    fi
    if grep -nE '(dynamic_cast|typeid)' "$f"; then
        fail "$f: RTTI is not used"
    fi
    lines=$(wc -l < "$f")
    if (( lines > 1000 )); then
        fail "$f: $lines lines; split files past ~1000 lines"
    elif (( lines > 600 )); then
        echo "warning: $f: $lines lines; aim for under ~600" >&2
    fi
done

if git ls-files | grep -E '^(third_party|vendor|external)/.*quat'; then
    fail "engine code is never vendored into this repository"
fi

big=$(git ls-files -z | xargs -0 -r du -k 2>/dev/null | awk '$1 > 1024 {print $2}')
if [[ -n "$big" ]]; then
    fail "files over 1 MiB are not committed (assets are fetched): $big"
fi

(( status == 0 )) && echo "source rules: ${#sources[@]} files clean"
exit "$status"
