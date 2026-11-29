# Cozy Builder Roadmap

The plan for the game. Phase scope comes from
[`docs/design.md` §9](docs/design.md#9-phasing); the engine side of each
dependency is tracked in quat-3d's ROADMAP ("Games" section and the item
tracks; snapshot in [`docs/engine-ref/quat-3d-ROADMAP.md`](docs/engine-ref/quat-3d-ROADMAP.md)).

## How work is organised

- Items are `G16.<n>`. Commits are titled `[G16.<n>] ...`, or
  `[G16.<n>.<m>] ...` for multi-commit items.
- Finish an item (warning-free build, tests green, box ticked here in the
  completing commit) before starting work that depends on it.
- Every item lists the **engine items** it needs. A phase starts only when
  those are in a released SDK pinned in `engine.lock`. Engine-free parts
  (pure rules, data, docs) may start earlier.
- Engine items never depend on game items. A need found here becomes an
  engine issue or ROADMAP entry in quat-3d, never game code in the engine.
- If an item's scope is wrong, edit this file first, in its own commit.

Engine priority order (quat-3d, after v0.1.0): P8 → G17.1 → G5.1 → G15.1 →
G18.1 → R23.1 → R23.2 → G19.1 → R9.5 → G18.2/G18.3 → E1 → G6.1 → G11.1 →
G17.2 → R25.1 → R25.2/R25.3 → R24 → R23.3.

## G16 — Cozy Builder

- [x] **G16.0 Design.** In quat-3d (PR #104); Part II moved here as
  [`docs/design.md`](docs/design.md) in G16.1.
- [ ] **G16.1 Project skeleton.** Split in two so the seed can land before
  the SDK:
  - [x] **G16.1 seed** *(PR #1; no engine dependency)*: vision README,
    CLAUDE.md, design moved here, this ROADMAP, STATUS, reading list; CMake
    skeleton with `find_package(quat3d CONFIG)` / `QUAT3D_SOURCE_DIR`
    fallback / `quat_add_game()` when defined; the engine-free `cozy_core`
    library and tests; `src/main.cpp` and the module registration with the
    builder camera placeholder, written against the design's API;
    `game.json` format 2; `engine.lock`; CI (format, docs, source rules,
    engine-free build, SDK build once pinned); CC0 asset plan and fetch
    script stub.
  - [ ] **G16.1 runs and packages** *(after the SDK)*, in two phases by
    what each SDK release contains:
    - [x] **Phase A, SDK v0.1.0** *(PR #4)* (P8, G5.1, G15.1, P4, R22.1): pin v0.1.0
      in `engine.lock` with the archives' SHA-256s; the SDK-bump flow
      (`scripts/sdk-bump.sh`, `docs/sdk-bump.md`); `engine_api.hpp` spelled
      against the installed headers, G17.1 spellings built only when the SDK
      has them; the fixed meadow scene (terrain + grass + WorldClock) with
      the builder camera rig at the owner's numbers and the action map at
      `assets/input/actions.json` (G5.1's project-map path); `game.json`
      format 1; the game runs on the SDK's `quat-player` (data + Lua) and
      `quat-pack` packages it, smoke-tested on Linux, Windows and macOS;
      Linux screenshots in CI; real URLs, SHA-256s and licence records in
      the asset manifest where the hosts are reachable.
    - [x] **Phase B, SDK v0.2.0** *(PR #6)* (G17.1, R25.1): pin v0.2.0; the native
      `cozy_builder_module` registration and the `cozy-builder` players via
      `quat_add_game()`, `game.json` format 2; the meadow's season and
      climate (scene + Lua glue; native season access waits for
      quat-3d#173); packaged, smoke-tested and screenshot on the game's own
      player.
    - [ ] **Kit pins** *(needs a session that reaches `kenney.nl`,
      `quaternius.com` and `opengameart.org`)*: the Quaternius / Kenney kit
      pins and the seasonal inventory of the nature kit. Split out of
      phase B, which needs no assets.

  *Engine: P8 (SDK), G17.1 (game modules, `quat_add_game`, `game.json`
  format 2), G5.1 (action maps), G15.1 (camera rig), P4 #55 (packaging);
  R22.1 #87 (WorldClock) and R25.1 (SeasonState) for the meadow scene.*
- [ ] **G16.2 Walls.** Strokes → wall curve network, junction rules
  (pillars, corner towers), profile sweep with terrain adaptation, stones in
  courses, crenellations, box colliders, picking, erase, ghost + validation;
  `build_wall_path`, `build_remove`, `build_query`, `build_validate`.
  *Engine: G18.1–G18.3 (splines, networks, strokes), R23.1 (geometry
  kernel), R23.2 (dynamic meshes), R9.5 (placement).*
- [ ] **G16.3 Buildings and roofs.** Footprints, merge groups, floors,
  CGA-style façade rules (door near a path, windows by bay), straight-
  skeleton hip / gable / mansard roofs and cone tower roofs, foundation
  flattening + plinth, towers; `build_house`, `build_tower`, `build_styles`.
  *Engine: R23.1, G19.1 (terrain edits). Game: G16.2.*
- [ ] **G16.4 Paths, gates, fences, ivy.** Brush-painted paths (terrain
  paint + decals + stepping stones), gates where paths cross walls and
  fences, ivy growth; `build_path`, `build_fence`.
  *Engine: G19.1, R24 (decals), R9.5. Game: G16.2.*
- [ ] **G16.5 Decoration and mood.** Free props with surface alignment,
  foliage brush, lamps on at dusk from `SkyState`, window glow, weather
  presets (Lua); `build_place`, `build_paint_foliage`.
  *Engine: R9.5, R22.1 #87 (sky / clock), R13.1 #64 (weather), A6 #19
  (emissive custom data).*
- [ ] **G16.6 Build UI, undo / redo, save / load.** Tool bar, style strip,
  mood panel, menu + slots, autosave; `build_undo` / `build_redo`.
  *Engine: G6.1 (runtime UI), E1 (command stack), G11.1 (saves).*
- [ ] **G16.7 MCP and the `build-town` skill.** G17.2 declarations for every
  `build.*` tool, the skill, a demo town from a command list, golden
  screenshots (noon / dusk / night / rain) in this repository's CI.
  *Engine: G17.2 (declared game MCP tools), #20 (screenshot harness in the
  SDK). Game: G16.2–G16.6.*
- [ ] **G16.8 Scale and polish.** The performance targets (design §7) on a
  stress town, GPU detail generation where budgets miss, grow-in
  animations, tilt-shift DoF, a packaged release.
  *Engine: R9.4 (GPU culling / LOD), R23.3 (GPU-generated meshes), R20 #79
  (tilt-shift DoF), R4 #82 (profiling).*
- [ ] **G16.9 Ambient life** *(optional, late)*: villagers and sheep on
  `NavAgent` with behaviour trees, birds as boids flocks (Reynolds 1987),
  navmesh refreshed on edits.
  *Engine: R23.2 (nav dirtiness), existing navigation, R10.3 or instanced
  birds. Scheduled after water and bridges.*
- [ ] **G16.10 Seasons.** Climate profile; per-asset seasonal variants
  (ramps, leaf drop, blossom, bare variants); snow affinity in styles; roof
  snow caps; path `snow_clear`; seasonal audio and decorations; the season
  dial; four-season golden screenshots.
  *Engine: R25.1–R25.3 (season state, seasonal materials, snow masks), G1
  (audio buses). Game: G16.5; runs beside G16.6–G16.8.*

**Later, not yet scheduled:** generated maps (after the fixed meadow);
gamepad support (G5.2 / G6.1 focus); water, ponds and bridges (after
engine R16, with R25.4 frozen water), before G16.9.
