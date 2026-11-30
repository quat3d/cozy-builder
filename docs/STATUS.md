# Status

_Updated 2026-11-29 (G16.1 runs and packages, phase B on SDK v0.2.0)._

## In flight

- **G16.1 phase B: done** (branch `g16.1/sdk-v0.2.0`, PR #6, awaiting
  review): quat-3d SDK v0.2.0 pinned; the game is a native module in its own
  `cozy-builder` player; the meadow has a season and climate. CI builds,
  tests, packages and smoke-tests on Linux, Windows and macOS (all green,
  run 46315892665) and publishes the Linux screenshots. G16.1 stays open for
  the kit pins. Phase A (v0.1.0, PR #4) is merged.
- The quat-3d repository moved to `quat3d/quat-3d`; `engine.lock`, the SDK
  scripts and the docs use the new path.
- Next after phase B: G16.2 walls (splines G18 and the geometry kernel R23
  are in v0.2.0), when the orchestrator starts it.

## What runs (SDK v0.2.0)

- `engine.lock` pins v0.2.0. This session could not reach the GitHub API
  for the release's asset digests, so it hashed the downloaded archives into
  `engine.lock`; CI's `scripts/sdk-bump.sh --verify` confirmed them against
  the published digests.
- **Game module and players (G17.1).** `cozy_builder_module`
  (`src/cozy/register.cpp`) registers `cozy.camera.ensure_builder_rig` in
  the `input` phase; `quat_add_game(... MODULES)` builds `cozy-builder`,
  `cozy-builder-shipping` and `cozy-builder-editor` with generated entry
  points (no `main.cpp`). The G17.1 spellings moved from
  `engine_modules.hpp` to `engine_api.hpp`; the tests load the module with
  `ModuleSet::load` and run its phase. The engine steps camera rigs before
  the module phases, so a rig the system adds drives the view from the next
  frame.
- **`game.json` format 2**: `modules: ["cozy_builder"]`, `mcp: "mcp"`
  (`mcp/README.md`; the first game tools come with G16.2), `engine:
  ">=0.2,<0.3"`. `find_package(quat3d 0.2)` follows from `engine.lock`.
- **Seasons (R25.1).** The meadow's `Season` entity: `independent` mode
  with `drive_clock_date`, a 40-minute year (`phase_rate` 1/2400), starting
  mid-May (year phase 0.153), seeded weather (`weather_auto`), and the
  temperate climate of design §5.16 inline as its `climate` component.
  `mood.lua` holds the season (`H`, manual mode) and steps to the next one
  (`N`) through Lua `season`. The clock's `fixed_day` is off: the season
  owns the date.
- **v0.2.0 breaking changes**: the meadow has no point lights or emissive
  materials, so the photometric units change nothing in its data;
  `dir_light.intensity` and `sun_intensity` keep their values. The game
  owns its camera (#180); `QUAT_FREE_CAMERA=1` gives a debug view. No game
  shaders, so Slang 2025.12 changes nothing here.
- **Verified locally** on Linux (clang 18 + libc++, Mesa lavapipe under
  Xvfb): warning-free build, 34/34 tests (with the module, negative season
  checks and the mood script's H / N keys in the SDK's Lua), `quat-pack` with the game's
  player, the SDK's package smoke test (`[game] native modules:
  cozy_builder`, start scene, action map, screenshot), and the screenshots:
  noon 0.536, dusk 0.465, night 0.047 mean luma, in order. CI matches
  (on v0.1.0 dusk was 0.140: #211).

## Blockers and engine asks

- **quat-3d#173: public `WorldClock` / `SeasonState` header.** Still not in
  v0.2.0 (in progress). Native season logic (lamps at dusk, the season dial,
  applying `data/seasons/climate.json`) waits for it; `engine_api.hpp` and
  `engine_modules.hpp` cite it. Until then the season is scene data and Lua.
- **quat-3d#260: star catalogue in the SDK.** The v0.2.0 SDK installs no
  `assets/sky/bright_stars.qsc`, and neither `quat_add_game()` nor
  `quat-pack` stages it, so an SDK-built player logs `no star field: star
  catalogue: cannot open …/assets/sky/bright_stars.qsc` and the night sky has
  no stars. The catalogue is engine data and is not copied here. The night
  screenshot's band and caption cite it; re-measure once it ships.
- **quat-3d#261: `quat-pack` ships the `mcp` folder.** `game.json`'s
  `mcp` must exist on disk when the project loads, but `quat-pack` does not
  stage it, so a packaged format-2 game with `mcp` fails at boot (`game.json:
  mcp: no such file or directory`). Worked around in data: `game.json` lists
  `mcp` in `content` (`mcp/README.md`); drop it from `content` once a pinned
  SDK ships #261.
- **quat-3d#211: exposure at low sun** (fix in flight as #214). Dusk renders
  at nearly noon brightness. `scripts/screenshots.sh` widens the dusk band
  to 0.55 and adds a noon > dusk > night order check; restore the 0.30
  ceiling when a pinned SDK has #214. Night's band is 0.002-0.10 (was
  0.001-0.03): v0.2.0's night sky and auto-exposure (#127) show a moonlit
  meadow (0.047); narrow it to the measured luma once #214 and #260 ship.
- **quat-3d#172 (Windows SDK `bin/` DLLs)**: still open in v0.2.0.
  `scripts/stage-player.sh` stages the game's player with its full DLL
  closure. `quat_add_game()` already copies every `deps/bin` DLL next to the
  player, so the script mostly checks the closure now.
- **quat-3d#194 (libunwind log spam)**: still open in v0.2.0;
  `scripts/screenshots.sh` filters it from its own logs only.
- quat-3d#191 (macOS device loss at first present) is listed as known in
  v0.2.0; CI keeps no retry.
- quat-3d#189 landed: `engine/input/*` and `engine/version.hpp` are in the
  SDK's stable set (`scripts/sdk-headers.allow`).
- quat-3d#174 (GPU-free scene decode) is open: `data_check.cpp` still walks
  the scene file itself.
- **Asset hosts.** `kenney.nl`, `quaternius.com` and `opengameart.org` are
  still outside this session's network allowlist: the kit pins are now their
  own ROADMAP item.

## Open questions for the owner

- `game.json` id `io.github.tomerab1.cozy-builder` (the package name is
  `cozy-builder`). The repository moved to `quat3d/cozy-builder`; the id is
  unchanged because changing it renames the package (the macOS bundle id
  among others). Keep it or change it: the owner's call.
- The climate numbers are a stylised central-European lowland year (design
  §5.16); tune them with G16.10's four-season screenshots.

## Next

1. Review and merge PR #6.
2. G16.2 walls, once the orchestrator starts it.
3. Pin the Quaternius and Kenney kits from a session that can reach their
   hosts; the nature kit's seasonal inventory.
