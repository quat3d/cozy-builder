# Status

_Updated 2026-11-28 (G16.1 runs and packages, phase A)._

## In flight

- **G16.1 phase A: done** (branch `g16.1/sdk-v0.1.0`, PR #4, awaiting
  review): quat-3d SDK v0.1.0 pinned; the meadow boots on the SDK's
  `quat-player` and packages with `quat-pack`; CI builds, tests, packages
  and smoke-tests on Linux, Windows and macOS (all green), and captures
  Linux screenshots. Phase B waits for SDK v0.2.0.
- Engine asks are filed in quat-3d: #172 (Windows SDK DLLs), #173 (public
  WorldClock header), #174 (GPU-free scene decode); the native player is
  #140 (G17.1).
- **Filed in quat-3d after the owner's review of PR #4:**
  - quat-3d#191: player device loss at present on the MoltenVK paravirtual
    GPU is fatal with no diagnostics. The SDK's `quat-player-shipping` hit
    `[fatal] vkQueuePresentKHR failed (-4)` (`VK_ERROR_DEVICE_LOST`) on its
    first present in the SDK's package smoke test on `macos-15`, after the
    scene loaded ([job 141159774130](https://github.com/tomerab1/cozy-builder/actions/runs/46203152517/job/141159774130),
    artifact `smoke-macos-arm64`); the re-run passed. CI keeps no retry.
  - quat-3d#189: list `engine/input/*` and `engine/version.hpp` in the SDK's
    stable header set. `scripts/sdk-headers.allow` and `engine_api.hpp` cite
    it at those headers.
  - quat-3d#194: the SDK Linux player logs "libunwind:
    __unw_add_dynamic_fde: bad fde: FDE is really a CIE" dozens of times per
    run (the SDK's libc++ / libunwind build and the unwind tables it
    registers). `scripts/screenshots.sh` filters it from its own logs only.

- CI publishes the Linux screenshots to the `ci-screenshots` branch
  (`runs/<pr-N or branch>/<sha>/<scene>.png`, `index.md`), for reviewers
  who cannot download Actions artifacts. The branch is one parentless commit,
  rebuilt per publish and force-pushed with a lease (last 20 runs per key,
  none older than 30 days), so clones never carry old PNGs.
- G16.x polish: the engine's grass draw radius ends in a hard circular edge
  onto the bare terrain (quat-3d #27), the most visible thing in the noon
  frame (owner's review of PR #4).

## What runs (SDK v0.1.0)

- `engine.lock` pins v0.1.0. `scripts/sdk-fetch.sh` downloads, verifies and
  unpacks it; CI checks the pins against the release's asset digests
  (`scripts/sdk-bump.sh --verify`).
- `src/cozy/engine_api.hpp` is spelled against the installed v0.1.0 headers:
  `CameraRig` / `CameraRigInput` / `RigBounds` (G15.1), `parse_action_map`
  (G5.1), `load_game_project` (P4), the scene codec. `cozy_sdk` checks the
  project's data through those parsers; the SDK tests run it.
- The meadow (`assets/scenes/meadow.json`): a 512 m terrain tile, GPU grass,
  mild weather, and a WorldClock (50° N, May, a 12-minute day with
  `fixed_day`) driving the sun. The camera is the G15.1 rig with the owner's
  numbers (−40° at 6 m to −65° at 180 m on log distance, about −54° at
  40 m; bounds ±100 m plus a 20 m margin), driven by
  `assets/input/actions.json`. `assets/scripts/cozy/mood.lua` scrubs the time
  of day (`,` / `.`) and pauses the day cycle (`T`).
- Verified locally on Linux (Mesa lavapipe under Xvfb): the player loads the
  scene and the action map, generates the terrain and renders it;
  `quat-pack` packages it and the SDK's smoke test passes on the package;
  the screenshots at noon and dusk pass their checks, and night is dark (no
  night sky until R22.2).

## Blockers and engine asks

- **G17.1 (game modules) is not in v0.1.0.** v0.1.0's `quat_add_game()`
  builds an executable from the game's own `main()`, but the SDK installs no
  runtime entry point that a native `main()` can call to open the window and
  boot a scene (`load_scene` needs the renderer's GPU allocator, which is
  not installed). So the native module (`register.cpp`), `main.cpp` and the
  `cozy-builder` player wait for G17.1; CMake builds them only when the SDK
  defines `quat_add_game_module()`. Phase A runs on `quat-player`.
- **Engine ask: `WorldClock` public header.** v0.1.0 installs no
  `engine/scene/world_clock.hpp`: the clock is reachable only through the
  scene codec (`world_clock` JSON), Lua `time.*` and remote `time.*`. Native
  game systems (lamps at dusk, design §5.9, reading the sun elevation) need
  the component and the derived sky state in the stable header set.
- **Engine ask: scene loading without a GPU.** Decoding a scene file into a
  `Scene` for data checks or headless tests means re-implementing the file's
  entity walk (`src/cozy/data_check.cpp`), because `load_scene` needs
  `rhi::GpuAllocator`. A device-free `load_scene` (meshes unresolved) or a
  public `decode_scene_entities` would remove that duplication.
- **Engine ask: complete Windows SDK `bin/`.** v0.1.0's Windows SDK ships
  `GameNetworkingSockets.dll`, `ktx.dll` and `ktx_read.dll` in `bin/` without
  what they import (`libcrypto-3-x64.dll`, `zstd.dll`, only in `deps/bin/`).
  `quat-pack --player <sdk>/bin/quat-player.exe` copies the DLLs next to the
  player, so its packages miss those two and the SDK's own smoke test
  rejects them. CI stages the player with its full import closure
  (`scripts/stage-player.sh`) until the SDK's `bin/` is complete.
- R25.1 (SeasonState) is not in v0.1.0: the meadow has no seasons yet.
- **Asset hosts.** `kenney.nl`, `quaternius.com` and `opengameart.org` are
  outside this session's network allowlist: the Quaternius and Kenney kits
  stay `TBD`, and the nature kit's seasonal inventory waits for its archive.
  The Poly Haven textures are pinned.

## Open questions for the owner

- `game.json` is format 1 for v0.1.0 (`id` `io.github.tomerab1.cozy-builder`,
  which names the package `cozy-builder`). Confirm the reverse-DNS id.
- The night frame is near-black until R22.2 draws the night sky and G16.5
  adds lamps; the screenshots check that it is dark rather than lit.

## Next

1. Phase B on SDK v0.2.0 (G17.1, R25.1): bump with `scripts/sdk-bump.sh`,
   build the native module and player, `game.json` format 2, SeasonState.
2. Pin the Quaternius and Kenney kits from a session that can reach their
   hosts; the nature kit's seasonal inventory.
3. G16.2 walls, once G18 splines and R23 geometry are in a released SDK.
