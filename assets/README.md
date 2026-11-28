# Assets

The look is stylised PBR in a medieval / fairy-tale village (design §6).
The procedural generators need few meshes: materials, detail meshes
(window frames, doors, shutters, chimneys), props and foliage. Stones and
roofs are generated.

## Layout

| Path | Content | Committed |
|---|---|---|
| `assets/scenes/` | the fixed meadow scene (`meadow.json`) | yes |
| `assets/input/` | the action map, `actions.json` (G5.1) | yes |
| `assets/scripts/` | Lua glue (G7): `cozy/mood.lua` | yes |
| `assets/icons/` | tool-bar and style-strip icons | yes (small) |
| `assets/third_party/<id>/` | extracted CC0 kits, from `scripts/fetch-assets.sh` | **no** (gitignored) |
| `assets/third_party/LICENSES.md` | source, licence, SHA-256 and date per kit, written by the fetch script | **no** (regenerated) |

Large archives and binaries are never committed; CI fails on tracked files
over 1 MiB (`scripts/check-source-rules.sh`).

## CC0 sources

| Kit | Licence (to verify) | Use |
|---|---|---|
| [Quaternius — Medieval Village MegaKit](https://quaternius.com/packs/medievalvillagemegakit.html) ([itch.io](https://quaternius.itch.io/medieval-village-megakit)) | CC0 1.0, per the pack page and itch.io listing | **Primary**: doors, windows, shutters, chimneys, props. Only models in the free Standard tier. |
| [Quaternius — Stylized Nature MegaKit](https://quaternius.com/packs/stylizednaturemegakit.html) ([OpenGameArt](https://opengameart.org/content/stylized-nature-megakit)) | CC0, per the pack page | Trees, bushes, flowers and rocks for the foliage brush and seasons. |
| [Kenney — Fantasy Town Kit](https://kenney.nl/assets/fantasy-town-kit) ([OpenGameArt](https://opengameart.org/content/fantasy-town-kit)) | CC0, per [Kenney's support page](https://kenney.nl/support); a licence file ships in the zip | Secondary: fences, market stalls, stylised props; fallback for gaps. |
| [Poly Haven](https://polyhaven.com/license) textures | CC0 | Tiling materials (plaster, castle brick, roof tiles, planks, rocky trail), pinned in the manifest; more through the engine's `asset_search` / `asset_fetch` MCP tools. |

**State of the manifest (2026-11-28).**

- **Poly Haven: pinned.** Five 1k texture sets (plaster, castle brick, roof
  tiles, planks, rocky trail; base colour, OpenGL normal and
  AO/roughness/metal each) with their `dl.polyhaven.org` URLs and SHA-256s.
  Each file's MD5 and size were checked against `api.polyhaven.com/files`
  when pinned. CI fetches them all on every run.
- **Quaternius and Kenney: pending.** `quaternius.com`, `kenney.nl` and
  `opengameart.org` are outside the network allowlist of the sessions that
  did the pinning, so their archives, URLs and licence files have not been
  seen yet. They stay `TBD` and the fetch script refuses them. To pin one:

  1. Download the archive (Quaternius and Kenney serve downloads through their
     pages; the OpenGameArt mirrors give stable `https://` zip URLs).
  2. Open the licence file inside the archive and confirm CC0 1.0.
  3. Put the SHA-256 and the URL (or `manual`) into `scripts/assets.manifest`.
  4. Run `scripts/fetch-assets.sh <id>` (or `--from <dir>`): it verifies the
     checksum, extracts the archive and records the licence in
     `assets/third_party/LICENSES.md`.

## Fetch script

`scripts/fetch-assets.sh` reads `scripts/assets.manifest` (tab-separated:
id, licence, sha256, url, page). A `.zip` is extracted after every member
path is checked (no absolute paths, `..` or symlinks); any other URL (a
texture map) is stored as one file under `assets/third_party/<id>/`. It
fails closed: only CC0-1.0, every file must match its pinned SHA-256, and
entries still marked `TBD` are listed as pending and never fetched.
`--check` validates the manifest only.

Still to do in G16.1 (blocked on the kit archives above):

- **the seasonal inventory of the nature kit**: per tree and bush, whether
  its leaves are a separate mesh or material (for `LeafDrop`) or it has a
  bare variant (for `SeasonalVariants`); where neither, the cook step strips
  the leaf material's triangles (design §6). It needs the Stylized Nature
  MegaKit archive opened, so it waits for that pin;
- extract only the models a per-kit manifest lists;
- record each kit's `scale` and `forward` in `data/kits.json` (measured on
  import; a test checks that a door is 1.9–2.3 m tall).
