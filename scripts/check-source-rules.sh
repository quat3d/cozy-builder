#!/usr/bin/env bash
# Enforces CLAUDE.md rules that a compiler cannot: the SDK-only include
# boundary, no exceptions, no ImGui, and file size limits.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
status=0
fail() { echo "error: $*" >&2; status=1; }

mapfile -t sources < <(git ls-files 'src/*' 'tests/*' | grep -E '\.(cpp|hpp|h|cc)$' || true)

for f in "${sources[@]}"; do
    if grep -nE '#\s*include\s*[<"](\.\./)*(src|quat-3d|quat3d)/' "$f"; then
        fail "$f: includes an engine source path; use installed <engine/...> headers only"
    fi
    if grep -nE '#\s*include\s*[<"]engine/(rhi|renderer|cook|net|editor)/' "$f"; then
        fail "$f: includes an engine header outside the stable SDK set (design §3.4)"
    fi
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
