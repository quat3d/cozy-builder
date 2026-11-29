# Cozy Builder

A cozy town builder in a medieval, fairy-tale meadow, built on the
[quat-3d](https://github.com/quat3d/quat-3d) engine.

You tend a small meadow and something lovely grows there. Drag once and a
stone wall with a crenellated top follows the hill. Draw a quick loop and it
becomes a cottage with a tiled roof, shuttered windows and a door facing the
path. Nothing is scored and nothing runs out. The joy is in small gestures
that turn into a lot of detail.

The camera looks down at about 55° and pans, zooms and rotates freely. You
draw walls, paths and fences as curves and sketch building footprints, and
the game generates the stones, arches, gates, windows, doors and roofs,
adapting all of it to the terrain. Props, lamps and foliage go anywhere.
Scrub the time of day and the lamps come on one by one at dusk. Let the
seasons turn, from spring blossom to autumn gold to snow on the roofs, and
set rain or fog for mood.

The full design is in [`docs/design.md`](docs/design.md), and the plan is in
[`ROADMAP.md`](ROADMAP.md).

## Pillars

- **Gesture → detail.** Small, freehand input; rich, rule-generated geometry.
- **Organic, not gridded.** Curves and sketched footprints, with
  junctions, merges and roofs worked out by rule.
- **No fail state.** The game adjusts placements instead of refusing them,
  and undo is always one key away.
- **Mood.** Day and night, seasons and weather are part of the play.
- **Exterior only.** No interiors, no cutaways.
- **The game is not baked into the engine.** It uses only the engine's
  public SDK, Lua and data. Generic capabilities go into quat-3d under
  generic names.

## Status

**Pre-alpha: G16.1 phase B, on quat-3d SDK v0.2.0** (pinned in
[`engine.lock`](engine.lock)). The fixed meadow boots and packages:

- terrain, GPU grass, weather, and a WorldClock running a 12-minute day,
  seen through the builder camera rig with the owner's numbers (design
  §5.12) and driven by the action map in `assets/input/actions.json`
  (WASD / arrows / edge pan, Q/E or right-drag orbit, wheel zoom to cursor,
  middle-drag grab; `,` and `.` scrub the time of day, `T` pauses the day);
- the year turns: a season (40-minute year, design §5.16) with a temperate
  climate drives the clock's date and the weather; `H` holds the season and
  `N` steps to the next one;
- the game is a native module (`cozy_builder`) in its own player,
  `cozy-builder`, built by the SDK's `quat_add_game()`; `quat-pack`
  packages it for Linux, Windows and macOS (CI smoke-tests every package).

See [`docs/STATUS.md`](docs/STATUS.md) for what is in flight.

## Building

Requirements: CMake ≥ 3.28, Ninja, Python 3, and the SDK's toolchain family
(clang 18 + libc++ on Linux, MSVC v14x on Windows, Apple clang on macOS),
plus the Vulkan headers and loader (`libvulkan-dev` on Linux, the Vulkan SDK
on Windows, Homebrew's `vulkan-loader vulkan-headers molten-vk` on macOS).

**Against the pinned SDK:**

```sh
sdk="$(scripts/sdk-fetch.sh host .sdk/quat3d)"    # download, verify SHA-256, unpack
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$sdk/lib/cmake/quat3d/quat3d-toolchain.cmake" \
  -DCOZY_REQUIRE_ENGINE=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

This builds the game module and three players in `build/src/`:
`cozy-builder`, `cozy-builder-shipping` (no remote control) and
`cozy-builder-editor` (the engine editor with the game's module). GoogleTest
comes from the SDK's `deps/`. The tests load the module the way the player
does and check `game.json`, the action map and the meadow scene through the
engine's own strict parsers.

**Run the game** (a development build opens this project):

```sh
build/src/cozy-builder
```

The game owns its camera; `QUAT_FREE_CAMERA=1` adds the engine's free-fly
debug view.

**Package it** for the host OS, and smoke-test the package headless:

```sh
cmake -B build -DQUAT_GAME_PACKAGE_BUILD=ON && cmake --build build   # bake no build path
"$sdk/bin/quat-pack" . --player build/src/cozy-builder --out dist
bash "$sdk/share/quat3d/scripts/smoke-test-package.sh" dist/cozy-builder-0.0.1-linux-x64.tar.gz \
  /tmp/smoke --exe cozy-builder --expect "[game] native modules: cozy_builder"
```

`quat-pack` ships `cozy-builder-shipping`. With `QUAT_GAME_PACKAGE_BUILD`
the development player needs `QUAT_GAME="$PWD"` to find the project.

**Screenshots** (Linux, Xvfb + Mesa lavapipe; noon, dusk and night):
`scripts/screenshots.sh build/src/cozy-builder screenshots`. CI publishes
each run's captures to the
[`ci-screenshots`](https://github.com/tomerab1/cozy-builder/blob/ci-screenshots/index.md)
branch (`runs/<pr-N or branch>/<sha>/<scene>.png`).

**Engine-free build** (no SDK; `cozy_core` and its tests only):

```sh
cmake -S . -B build-core -G Ninja && cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

On Linux with clang, pass `-stdlib=libc++` and
`-DCOZY_GTEST_SOURCE_DIR=/usr/src/googletest` (see CI).

**Against a local quat-3d checkout (engine co-development only):**
`-DQUAT3D_SOURCE_DIR=/path/to/quat-3d` `add_subdirectory()`s the engine
instead of calling `find_package`. Game CI never uses this mode.

Options: `COZY_BUILD_TESTS` (ON), `COZY_REQUIRE_ENGINE` (OFF: fail instead
of skipping the engine-dependent targets), `COZY_WARNINGS_AS_ERRORS` (OFF;
CI sets it ON).

**Updating the SDK:** [`docs/sdk-bump.md`](docs/sdk-bump.md).

**Assets.** Third-party CC0 assets are downloaded, never committed:
`scripts/fetch-assets.sh` (see [`assets/README.md`](assets/README.md)).

## Licence

Code: MIT ([`LICENSE`](LICENSE)). Third-party assets keep their own licences
(CC0), recorded by the fetch script.
