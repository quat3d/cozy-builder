#!/usr/bin/env bash
# Fails when a tracked C++ file differs from .clang-format output.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
CLANG_FORMAT="${CLANG_FORMAT:-clang-format-18}"
command -v "$CLANG_FORMAT" >/dev/null || { echo "error: $CLANG_FORMAT not found" >&2; exit 2; }
mapfile -t files < <(git ls-files '*.cpp' '*.hpp' '*.h' '*.cc')
[[ ${#files[@]} -eq 0 ]] && exit 0
"$CLANG_FORMAT" --dry-run --Werror "${files[@]}"
echo "format: ${#files[@]} files clean"
