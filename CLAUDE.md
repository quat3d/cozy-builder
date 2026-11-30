# Cozy Builder — CLAUDE.md

## Project Overview
A cozy, exterior-only town builder in the style of Tiny Glade, set in a medieval /
fairy-tale village, built on the **quat-3d** engine. The player draws walls and paths as
curves and sketches building footprints; the game generates stones, arches, windows,
doors and roofs that adapt to the terrain. Day / night with lamps at dusk, seasons and
weather set the mood. There is no fail state. Design: [`docs/design.md`](docs/design.md).

The bar is the engine's: **production quality, the proper technique over the cheap one**,
correct and well-architected first. Engine rules this file mirrors come from quat-3d's
`CLAUDE.md` (snapshot: [`docs/engine-ref/quat-3d-CLAUDE.md`](docs/engine-ref/quat-3d-CLAUDE.md)).

---

## The SDK-only boundary (hard rule)

**The game is not baked into the engine.** This repository consumes quat-3d only as an
installed SDK (ROADMAP P8 in quat-3d):

- Build with `find_package(quat3d CONFIG)` and link `quat3d::` targets only. The
  development override `QUAT3D_SOURCE_DIR` (see README) must produce the same targets;
  game CI never uses it once an SDK release is pinned in `engine.lock`.
- Include only the SDK's **installed public headers** (`<engine/...>` from the stable set
  in [design §3.4](docs/design.md#34-public-api-surface-versioning-and-abi-policy)).
  Never include engine `src/` paths, never include `engine/rhi`, `engine/renderer`,
  `engine/cook`, `engine/net` internals or editor headers, and **never include ImGui**.
  Game components reach the inspector through field tables.
- **Never vendor, copy or patch engine code here.** A missing capability is an engine
  item: open an issue or ROADMAP entry in quat-3d, named for what it does (`CameraRig`,
  not `BuilderCamera`). Never push to quat-3d from this repository's sessions.
- `docs/engine-ref/` holds read-only snapshots of engine documents. Refresh them from
  quat-3d; never edit them here.
- Only `src/cozy/engine_*.hpp` include engine headers, and only those in the
  stable-set allowlist `scripts/sdk-headers.allow`. Code that calls an SDK API not yet
  released goes through [`src/cozy/engine_modules.hpp`](src/cozy/engine_modules.hpp),
  which names the engine item each spelling depends on; released API is aliased in
  [`src/cozy/engine_api.hpp`](src/cozy/engine_api.hpp). For unreleased items that
  covers member names, enumerators and signatures, not just type names: game code uses
  only the aliases, game-side PODs and adapters there. When the item ships, move its
  spellings into `engine_api.hpp` (docs/sdk-bump.md).
- `scripts/check-source-rules.sh` enforces the include rules in CI (an allowlist, not a
  denylist).

## Game architecture

- Game logic is **systems over the engine ECS**, registered through the public
  `engine::game::Registrar` (G17.1): stateless free functions in named phases, explicit
  ordering. State lives in components, singleton components and game-owned stores, never
  in system objects. Plain POD components; logic goes in systems.
- **Intent vs derived** (design §5.1): only player intent is saved, undone and sent over
  MCP. Derived geometry is `Transient`, regenerated deterministically from intent, seed,
  style data and rules version. No global RNG.
- Generation jobs are pure functions of copied inputs; the ECS is touched on the main
  thread only, with no locks.
- **Lua** (the engine's G7 API) is for light gameplay glue the engine exposes to scripts:
  mood presets, tutorial hints, tuning. Heavy generation stays native C++.
- **Data-driven**: styles, props, kits, seasons, input maps and UI layouts are JSON under
  `data/`, `input/`, `ui/`, validated strictly through the engine's `core::JsonFields`.
  All external data is untrusted; never call `nlohmann::json::get`/`value` on it.
- MCP calls go through the same validation, generation and undo stack as the player.

## Coding conventions

- **C++23.** `std::expected<T, E>` for fallible operations. **No exceptions, no RTTI**,
  no `throw`/`try`. No raw owning pointers, no `new`/`delete`.
- `snake_case` for functions and variables, `PascalCase` for types and concepts,
  `SCREAMING_SNAKE_CASE` for macros only. `#pragma once`. `[[nodiscard]]` on anything
  returning a status or resource. Implementation-private functions in anonymous
  namespaces.
- **Files stay small**: aim for under ~600 lines per file; past ~1000 lines a file must
  be split by responsibility. There is no hand-written `main()`: `quat_add_game()`
  generates the players' entry points around the game module.
- Build warning-free (`-Wall -Wextra -Wshadow -Wpedantic`, `/W4`); CI turns warnings
  into errors.
- Formatting: `.clang-format` (clang-format 18). quat-3d has no `.clang-format` yet; this
  one follows the style of the engine's code samples (4-space indent, left-aligned `&`
  and `*`, 100 columns). If the engine adds one, match it.
- **No prose in source.** Text written for a person or a model (MCP tool descriptions,
  skills, help text) lives in Markdown (`mcp/tools/*.md`, `mcp/skills/`). Code keeps
  error messages, short UI strings and brief comments.
- **Cite techniques in [`docs/reading.md`](docs/reading.md).** Implementing a published
  technique (paper, talk, article)? Cite it in a short comment at the implementation and
  add it to `docs/reading.md` in the same PR.

## Testing

- **GoogleTest**, under `tests/<area>/*_test.cpp`, built into `cozy_builder_tests` and run
  by CTest. New behaviour comes with a test the headless runner executes.
- Generation is tested with deterministic goldens, 1-vs-N-thread equality, incremental ==
  full regeneration, undo/redo and save/load round trips (design §8). Golden updates are
  deliberate (`--update-goldens` plus a `rules_version` bump).
- Engine-free code (pure rules, math, validation) lives in `cozy_core` so it builds and
  tests without the SDK.

## Development process

- Start every session by reading [`docs/STATUS.md`](docs/STATUS.md) and update it before
  ending. Keep `README.md` current when build steps or features change.
- Work follows [`ROADMAP.md`](ROADMAP.md): items `G16.<n>`, commits titled
  `[<ID>] <description>` or `[<ID>.<n>] ...` for multi-commit items. Finish an item before
  starting dependent work. Tick the checkbox in the commit that completes it. If scope is
  wrong, update `ROADMAP.md` first.
- Each item lists the engine items it needs. Do not start a phase whose engine
  dependencies are not in a released SDK; work on engine-free parts, or record the need.
- **Attribution.** Commit messages end with:

  ```
  Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
  Claude-Session: <session URL>
  ```

  PR bodies say what is verified and what is open, and end with
  `🤖 Generated with [Claude Code](https://claude.com/claude-code)`, a blank line, and
  the session URL. GitHub comments end with the footer
  `_Generated by [Claude Code](https://claude.ai/code)_`.
- Push only to your own feature branch, never force-push shared branches, and never merge
  without the owner's or orchestrator's go-ahead.

## Assets

- **Never commit large binaries or third-party kits.** `scripts/fetch-assets.sh` downloads
  pinned archives, verifies SHA-256 and records licences under `assets/third_party/`
  (gitignored). Only CC0 sources; see [`assets/README.md`](assets/README.md).
- Units are metres, Y-up; each kit gets a measured `scale` and `forward` in
  `data/kits.json`.

## What Claude should never do here

- Never include engine private headers, ImGui, or any engine header outside the SDK's
  installed set.
- Never copy, vendor or patch engine code; never push to quat-3d.
- Never throw exceptions or use RTTI.
- Never save derived geometry, or bypass validation/undo for MCP calls.
- Never commit third-party asset archives or binaries.
- Never put model- or person-facing prose in source files.
