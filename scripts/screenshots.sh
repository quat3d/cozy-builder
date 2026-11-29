#!/usr/bin/env bash
# Boots the meadow in the game's own player (cozy-builder, quat-3d G17.1)
# under Xvfb + Mesa lavapipe at a few times of day, checks each capture
# (scripts/capture.py) and writes PNGs plus results.tsv to <out-dir>. The
# scene owns its WorldClock and season (QUAT_TIME is ignored then), so each
# row runs a temporary copy of the project with the clock set to that time
# and frozen, and the season held in mid-May with the authored weather.
#
#   scripts/screenshots.sh <cozy-builder player> <out-dir>
#
# Exit 1 when any row crashed, timed out or failed its capture check.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
player="${1:?usage: screenshots.sh <player> <out-dir>}"
out="${2:?usage: screenshots.sh <player> <out-dir>}"
mkdir -p "$out"
out="$(cd "$out" && pwd)"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

icds=(/usr/share/vulkan/icd.d/lvp_icd*.json)
export VK_ICD_FILENAMES="${VK_ICD_FILENAMES:-${icds[0]}}"

# name | local datetime | frames | min luma | max luma | check | caption
# Each row's luma band, plus the order check below (noon brighter than dusk
# brighter than night), shows the WorldClock's sun is what lights the meadow.
# Dusk's band is wide: v0.2.0's auto-exposure lifts low sun to about noon
# brightness (quat-3d#211, fix in flight as #214); bring its ceiling back to
# 0.30 once a pinned SDK has the fix.
# Night's band is 0.002-0.10 (0.001-0.03 on v0.1.0): v0.2.0 draws a night
# sky and its histogram auto-exposure adapts down to 10^-3 lux (quat-3d#127),
# so the meadow reads as moonlit (luma about 0.047), not black. The --dark
# check still requires a real render (colours, no exact-black block). Night
# is starless in SDK-built players: the SDK installs no star catalogue and
# neither quat_add_game() nor quat-pack stages it (quat-3d#260). Once #214
# and #260 are in a pinned SDK, re-measure and narrow the band to the
# measured night luma +/-50%, keeping it well under dusk.
rows=(
  "noon|2026-05-16T13:30:00+02:00|30|0.30|0.95||Meadow at midday, builder camera at 40 m (pitch about -54 deg)"
  "dusk|2026-05-16T21:05:00+02:00|30|0.03|0.55||Meadow at dusk (sun about 1 deg up); exposure lifts it toward noon (quat-3d#211)"
  "night|2026-05-16T23:45:00+02:00|30|0.002|0.10|--dark|Meadow at night: moonlit, no stars (quat-3d#260) or lamps (G16.5) yet"
)

printf 'name\tstatus\tluma\tcaption\n' > "$out/results.tsv"
failed=0
declare -A lumas=()
for row in "${rows[@]}"; do
  IFS='|' read -r name datetime frames min_luma max_luma check caption <<<"$row"
  project="$work/$name"
  mkdir -p "$project"
  cp -R "$root/game.json" "$root/assets" "$root/mcp" "$project/"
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
# Hold the season at the row's date (mid-May, year phase 0.153) and keep the
# authored weather, so a capture does not depend on the seeded sequence.
seasons = [e for e in scene["entities"] if "season" in e]
if len(seasons) != 1:
    sys.exit("expected one season entity")
seasons[0]["season"].update({"mode": "manual", "year_phase": 0.153,
                             "drive_clock_date": False, "weather_auto": False})
with open(path, "w", encoding="utf-8") as f:
    json.dump(scene, f, indent=2)
PY
  ppm="$out/$name.ppm"
  log="$out/$name.log"
  rm -f "$ppm"
  echo "::group::$name ($datetime)"
  code=0
  # The SDK's Linux player prints "libunwind: __unw_add_dynamic_fde: bad fde"
  # dozens of times (quat-3d#194); filtered from this log only, never hidden
  # in CI's package smoke test.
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
  lumas[$name]="$luma"
done

# The sun sets the order: noon > dusk > night.
if [ -n "${lumas[noon]:-}" ] && [ -n "${lumas[dusk]:-}" ] && [ -n "${lumas[night]:-}" ]; then
  if python3 -I -c 'import sys; n, d, t = map(float, sys.argv[1:]); sys.exit(0 if n > d > t else 1)' \
       "${lumas[noon]}" "${lumas[dusk]}" "${lumas[night]}"; then
    echo "order: ok (noon ${lumas[noon]} > dusk ${lumas[dusk]} > night ${lumas[night]})"
  else
    echo "order: noon ${lumas[noon]}, dusk ${lumas[dusk]}, night ${lumas[night]}: not noon > dusk > night"
    failed=1
  fi
else
  echo "order: not checked (a row has no capture)"
  failed=1
fi
exit "$failed"
