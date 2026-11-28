# Assets

The look is stylised PBR in a medieval / fairy-tale village (design §6).
The procedural generators need few meshes: materials, detail meshes
(window frames, doors, shutters, chimneys), props and foliage. Stones and
roofs are generated.

## Layout

| Path | Content | Committed |
|---|---|---|
| `assets/scenes/` | the fixed meadow scene (G16.1, after the SDK) | yes |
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
| [Poly Haven](https://polyhaven.com/license) textures | CC0 | Tiling materials (plaster, fieldstone, roof tiles, planks, path dirt), fetched through the engine's `asset_search` / `asset_fetch` MCP tools. |

**Licences to verify.** The design's licence notes come from the pages'
indexed text; nobody has opened the archives yet. Before pinning a kit:

1. Download the archive by hand (Quaternius and Kenney serve downloads
   through their pages, so the manifest URL is `manual`).
2. Open the licence file inside the archive and confirm CC0 1.0.
3. Put the archive's SHA-256 into `scripts/assets.manifest`; replace
   `manual` with a stable HTTPS URL if one exists.
4. Run `scripts/fetch-assets.sh --from <dir>`. It verifies the checksum,
   extracts the archive and records the licence in
   `assets/third_party/LICENSES.md`.

## Fetch script

`scripts/fetch-assets.sh` reads `scripts/assets.manifest` (tab-separated:
id, licence, sha256, url, page). It fails closed: only CC0-1.0, every
archive must match its pinned SHA-256, and entries still marked `TBD` are
listed as pending and never fetched. `--check` validates the manifest only
(CI runs it).

Still to do in G16.1, after the SDK:

- extract only the models a per-kit manifest lists;
- record each kit's `scale` and `forward` in `data/kits.json` (measured on
  import; a test checks that a door is 1.9–2.3 m tall);
- the seasonal inventory of the nature kit: separable leaves (`LeafDrop`)
  or a bare variant (`SeasonalVariants`) per tree.
