#!/usr/bin/env bash
# Prints one value from engine.lock: scripts/engine-lock.sh version
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
key="${1:?usage: engine-lock.sh <key>}"
[[ "$key" =~ ^[a-z0-9_]+$ ]] || { echo "error: bad key '$key'" >&2; exit 2; }
line=$(grep -E "^${key}[[:space:]]*=" engine.lock || true)
[[ -n "$line" ]] || { echo "error: engine.lock has no '$key'" >&2; exit 1; }
value=$(sed -E 's/^[^=]*=[[:space:]]*"([^"]*)".*$/\1/' <<<"$line")
if [[ "$key" == version && -n "$value" && ! "$value" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "error: engine.lock version '$value' is not MAJOR.MINOR.PATCH" >&2; exit 1
fi
if [[ "$key" == sha256_* && -n "$value" && ! "$value" =~ ^[0-9a-f]{64}$ ]]; then
    echo "error: engine.lock $key is not a SHA-256" >&2; exit 1
fi
printf '%s\n' "$value"
