#!/usr/bin/env bash
# Boots the meadow in the SDK's quat-player under Xvfb + Mesa lavapipe at a
# few times of day, checks each capture (scripts/capture.py) and writes PNGs
# plus results.tsv to <out-dir>. The scene owns its WorldClock (QUAT_TIME is
# ignored then), so each row runs a temporary copy of the project with the
# clock set to that time and frozen.
#
#   scripts/screenshots.sh <quat-player> <out-dir>
#
# Exit 1 when any row crashed, timed out or failed its capture check.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
player="${1:?usage: screenshots.sh <quat-player> <out-dir>}"
out="${2:?usage: screenshots.sh <quat-player> <out-dir>}"
mkdir -p "$out"
out="$(cd "$out" && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

icds=(/usr/share/vulkan/icd.d/lvp_icd*.json)
export VK_ICD_FILENAMES="${VK_ICD_FILENAMES:-${icds[0]}}"

# name | local datetime | frames | min luma | max luma | check | caption
# The luma ranges make day brighter than dusk brighter than night, so the
# WorldClock's sun is what lights the meadow.
rows=(
  "noon|2026-05-16T13:30:00+02:00|30|0.30|0.95||Meadow at midday, builder camera at 40 m (pitch about -54 deg)"
  "dusk|2026-05-16T21:05:00+02:00|30|0.03|0.30||Meadow at dusk (sun about 1 deg up)"
  "night|2026-05-16T23:45:00+02:00|30|0.001|0.03|--dark|Meadow at night: dark until the night sky (R22.2) and lamps (G16.5)"
)

printf 'name\tstatus\tluma\tcaption\n' > "$out/results.tsv"
failed=0
for row in "${rows[@]}"; do
  IFS='|' read -r name datetime frames min_luma max_luma check caption <<<"$row"
  project="$work/$name"
  mkdir -p "$project"
  cp -R "$root/game.json" "$root/assets" "$project/"
  python3 -I - "$project/assets/scenes/meadow.json" "$datetime" <<'PY'
import json
import sys

path, when = sys.argv[1], sys.argv[2]
with open(path, encoding="utf-8") as f:
    scene = json.load(f)
clocks = [e for e in scene["entities"] if "world_clock" in e]
if len(clocks) != 1:
    sys.exit("expected one world_clock entity")
clocks[0]["world_clock"].update({"datetime": when, "time_scale": 0.0})
with open(path, "w", encoding="utf-8") as f:
    json.dump(scene, f, indent=2)
PY
  ppm="$out/$name.ppm"
  log="$out/$name.log"
  rm -f "$ppm"
  echo "::group::$name ($datetime)"
  code=0
  # The SDK's Linux player prints "libunwind: __unw_add_dynamic_fde: bad fde"
  # dozens of times (an SDK libc++/libunwind build issue, to be filed in
  # quat-3d; docs/STATUS.md); filtered from the log only, never hidden in CI's
  # package smoke test.
  xvfb-run -a -s "-screen 0 1920x1080x24" \
    env SDL_VIDEO_DRIVER=x11 QUAT_GAME="$project" QUAT_NO_AUDIO=1 QUAT_NO_VSYNC=1 \
        QUAT_NON_FINITE_CHECK=1 QUAT_INPUT_USER_FILE= QUAT_MAX_FRAMES="$frames" \
        QUAT_SCREENSHOT="$ppm" \
    timeout --kill-after=15 900 "$player" 2>&1 | grep -v '^libunwind: ' > "$log" || code=${PIPESTATUS[0]}
  tail -n 20 "$log"
  echo "::endgroup::"
  luma=""
  if [ "$code" -eq 124 ] || [ "$code" -eq 137 ]; then
    status="timed out"
  elif [ "$code" -ne 0 ]; then
    status="crashed (exit $code)"
  elif ! grep -q '^\[game\] start scene loaded' "$log"; then
    status="start scene not loaded"
  elif [ ! -s "$ppm" ]; then
    status="no screenshot"
  elif ! python3 -I "$root/scripts/capture.py" check "$ppm" --min-luma "$min_luma" \
         --max-luma "$max_luma" ${check:+"$check"} >>"$log" 2>&1; then
    status="bad capture: $(tail -n1 "$log")"
  else
    status="ok"
  fi
  if [ -s "$ppm" ]; then
    luma="$(python3 -I "$root/scripts/capture.py" luma "$ppm")"
    python3 -I "$root/scripts/capture.py" png "$ppm" "$out/$name.png" --downscale 2
    rm -f "$ppm"
  fi
  [ "$status" = ok ] || failed=1
  printf '%s\t%s\t%s\t%s\n' "$name" "$status" "$luma" "$caption" >> "$out/results.tsv"
  echo "$name: $status${luma:+ (luma $luma)}"
done
exit "$failed"
