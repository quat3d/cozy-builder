# Status

_Updated 2026-11-28 (G16.1 seed)._

## In flight

- **G16.1 seed** (branch `seed/g16.1`): docs, rules, CMake skeleton, CI and
  asset plan. Nothing engine-dependent has been compiled yet.

## Blockers

- **The quat-3d SDK (P8) is not released.** `engine.lock` has no version, so
  CI skips the engine build. The engine-dependent code (`src/main.cpp`,
  `src/cozy/register.cpp`) is written against the design's API and has
  never been compiled. Each assumed spelling (types, members, enumerators,
  signatures) is in `src/cozy/engine_api.hpp` or `src/cozy/engine_player.hpp`.
- quat-3d `master` does not define `quat3d::` targets yet, so the
  `QUAT3D_SOURCE_DIR` mode cannot produce a usable engine either; CI does
  not try it.
- G17.1 (`Registrar`, `quat_add_game`, `game.json` format 2) and G15.1
  (`CameraRig`) are not merged.

## Open questions for the owner

- Camera pitch: the owner's numbers give about −54° at 40 m under G15.1's
  log-distance easing, not −60° (design §5.12).
- `game.json` fields beyond `format` / `modules` / `mcp` / `engine` are not
  documented in the engine snapshot; check them against P4's validator when
  the SDK lands.

## Next

1. When P8 ships: pin it in `engine.lock`, build the module in CI, fix the
   spellings in `engine_api.hpp`.
2. Fill the asset manifest with real URLs and SHA-256s, and record licences.
3. The rest of G16.1 (meadow scene, input map, screenshots, packaging).
