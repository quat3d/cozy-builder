#!/usr/bin/env bash
# Publishes one CI run's screenshots (scripts/screenshots.sh output) to the
# ci-screenshots branch, so reviewers can see renders without downloading
# Actions artifacts:
#   runs/<key>/<sha>/<scene>.png and results.tsv, plus index.md (newest first).
#
#   scripts/publish-screenshots.sh <screenshots-dir> <key> <sha>
#     key: pr-<N> or the branch name; sha: the commit the screenshots show
#
# The branch holds one parentless commit: each publish rebuilds it from the
# current tree plus this run and force-pushes with a lease on the tip it read,
# so the history (and every clone) stays one snapshot, and a concurrent
# publisher's run is never dropped (a lost lease retries from the new tip).
# Keeps the last 20 runs per key and drops runs older than 30 days.
#
# Needs GITHUB_TOKEN with contents: write and GITHUB_REPOSITORY.
# PUBLISH_REMOTE overrides the remote (tests).
set -euo pipefail
src="${1:?usage: publish-screenshots.sh <dir> <key> <sha>}"
key="${2:?usage: publish-screenshots.sh <dir> <key> <sha>}"
sha="${3:?usage: publish-screenshots.sh <dir> <key> <sha>}"
: "${GITHUB_TOKEN:?GITHUB_TOKEN is required}" "${GITHUB_REPOSITORY:?GITHUB_REPOSITORY is required}"
[[ "$key" =~ ^[A-Za-z0-9._/-]{1,100}$ && "$key" != *..* ]] || { echo "error: bad key '$key'" >&2; exit 2; }
[[ "$sha" =~ ^[0-9a-f]{7,40}$ ]] || { echo "error: bad sha '$sha'" >&2; exit 2; }
key="${key//\//-}"
src="$(cd "$src" && pwd)"
compgen -G "$src/*.png" >/dev/null || { echo "error: no PNGs in $src" >&2; exit 1; }

branch=ci-screenshots
keep=20
max_age_s=$((30 * 24 * 3600))
repo_url="${PUBLISH_REMOTE:-https://github.com/${GITHUB_REPOSITORY}.git}"
raw_base="https://raw.githubusercontent.com/${GITHUB_REPOSITORY}/${branch}"
auth="AUTHORIZATION: basic $(printf 'x-access-token:%s' "$GITHUB_TOKEN" | base64 | tr -d '\n')"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

git_() { git -C "$work" -c http.extraheader="$auth" "$@"; }

write_index() {
  {
    echo "# CI screenshots"
    echo
    echo "Renders of the meadow from cozy-builder CI (scripts/screenshots.sh), newest first."
    echo "Raw files: \`${raw_base}/runs/<key>/<sha>/<scene>.png\`."
    echo
    local run name status luma caption
    while IFS= read -r run; do
      echo "## ${run#runs/}"
      echo
      if [ -f "$work/$run/results.tsv" ]; then
        echo "| scene | status | luma | caption |"
        echo "|---|---|---|---|"
        while IFS=$'\t' read -r name status luma caption; do
          [ "$name" = name ] && continue
          echo "| [$name]($run/$name.png) | $status | $luma | $caption |"
        done < "$work/$run/results.tsv"
        echo
      fi
      for png in "$work/$run"/*.png; do
        name="$(basename "$png" .png)"
        echo "![$name]($run/$name.png)"
      done
      echo
    done < <(cd "$work" && for stamp in runs/*/*/published; do
               [ -f "$stamp" ] && printf '%s %s\n' "$(cat "$stamp")" "$(dirname "$stamp")"
             done | sort -rn | cut -d' ' -f2-)
  } > "$work/index.md"
}

for attempt in 1 2 3 4 5; do
  rm -rf "$work" && mkdir -p "$work"
  git -C "$work" init -q
  git_ remote add origin "$repo_url"
  tip=""
  if git_ fetch -q --depth 1 origin "$branch" 2>/dev/null; then
    tip="$(git_ rev-parse FETCH_HEAD)"
    git_ checkout -q --orphan snapshot "$tip"
  else
    git_ checkout -q --orphan snapshot
  fi
  dest="$work/runs/$key/$sha"
  rm -rf "$dest" && mkdir -p "$dest"
  cp "$src"/*.png "$dest/"
  [ -f "$src/results.tsv" ] && cp "$src/results.tsv" "$dest/"
  date -u +%s > "$dest/published"
  # Prune old runs of this key (by publish time).
  (cd "$work/runs/$key" && for d in */; do printf '%s %s\n' "$(cat "$d/published" 2>/dev/null || echo 0)" "${d%/}"; done |
     sort -rn | tail -n +$((keep + 1)) | cut -d' ' -f2- | xargs -r rm -rf)
  # Drop every run older than max_age_s (the one just added is new).
  now=$(date -u +%s)
  for stamp in "$work"/runs/*/*/published; do
    [ -f "$stamp" ] || continue
    if (( now - $(cat "$stamp") > max_age_s )); then rm -rf "$(dirname "$stamp")"; fi
  done
  find "$work/runs" -mindepth 1 -maxdepth 1 -type d -empty -delete
  write_index
  git_ add -A
  git_ -c user.name="github-actions[bot]" -c user.email="41898282+github-actions[bot]@users.noreply.github.com" \
    commit -q -m "screenshots: $key $sha" || { echo "nothing to publish"; exit 0; }
  if git_ push -q --force-with-lease="refs/heads/$branch:$tip" origin "HEAD:refs/heads/$branch"; then
    echo "published: ${raw_base}/runs/$key/$sha/"
    for png in "$dest"/*.png; do echo "  ${raw_base}/runs/$key/$sha/$(basename "$png")"; done
    exit 0
  fi
  echo "push raced (the branch moved since it was read; attempt $attempt); retrying" >&2
  sleep $((attempt * 3))
done
echo "error: could not publish after 5 attempts" >&2
exit 1
