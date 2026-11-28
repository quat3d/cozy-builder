# Cozy Builder

A cozy town builder in a medieval, fairy-tale meadow, built on the
[quat-3d](https://github.com/tomerab1/quat-3d) engine.

You tend a small meadow and something lovely grows there. Drag once and a
stone wall with a crenellated top follows the hill. Draw a quick loop and it
becomes a cottage with a tiled roof, shuttered windows and a door facing the
path. Nothing is scored and nothing runs out. The joy is in small gestures
that turn into a lot of detail.

The camera looks down at about 60° and pans, zooms and rotates freely. You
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

**Pre-alpha: the G16.1 seed.** This repository holds the design, the
roadmap, the repository rules and a build skeleton. The quat-3d SDK (P8) is
not released yet, so:

- the engine-free library `cozy_core` and its tests build and run today;
- the game executable and module are written against the API the design
  specifies (`src/cozy/engine_api.hpp` names each engine item that is still
  pending) and are only built once an SDK is found;
- CI runs format, docs and source-rule checks plus the engine-free build,
  and reports clearly that the engine build is skipped.

See [`docs/STATUS.md`](docs/STATUS.md) for what is in flight.

## Building

Requirements: CMake ≥ 3.28, a C++23 compiler, Ninja (recommended) and
GoogleTest (`find_package(GTest)`; on Ubuntu, `apt install libgtest-dev`).

**Engine-free build (works today):**

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

**Against an SDK release (once quat-3d publishes one).** `engine.lock` pins
the version and the SHA-256 of each archive. Download and verify the
archive, then point CMake at it:

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_PREFIX_PATH=/path/to/quat3d-sdk \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/quat3d-sdk/lib/cmake/quat3d/quat3d-toolchain.cmake \
  -DCOZY_REQUIRE_ENGINE=ON
cmake --build build
```

The SDK is static C++ with no ABI promise, so use the SDK's toolchain
family (clang + libc++ on Linux, MSVC v143 on Windows, Apple clang on
macOS); its toolchain file sets the flags.

**Against a local quat-3d checkout (engine co-development only):**

```sh
cmake -S . -B build -G Ninja -DQUAT3D_SOURCE_DIR=/path/to/quat-3d
```

This `add_subdirectory()`s the engine instead of calling `find_package`.
It needs the engine's own build prerequisites (see quat-3d's
`docs/DEVELOPMENT.md`) and an engine revision that defines the `quat3d::`
targets (P8). Game CI never uses this mode once an SDK is pinned.

Options: `COZY_BUILD_TESTS` (ON), `COZY_REQUIRE_ENGINE` (OFF: fail instead
of skipping the engine-dependent targets), `COZY_WARNINGS_AS_ERRORS` (OFF;
CI sets it ON).

**Assets.** Third-party CC0 kits are downloaded, never committed:
`scripts/fetch-assets.sh` (see [`assets/README.md`](assets/README.md)).

## Licence

Code: MIT ([`LICENSE`](LICENSE)). Third-party assets keep their own licences
(CC0), recorded by the fetch script.
