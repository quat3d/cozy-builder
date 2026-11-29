# Game MCP tools and skills

`game.json`'s `mcp` folder (quat-3d G17.2): the descriptions of the game's own
MCP tools and its workflow skills, written for a model. The tools themselves
are remote methods the `cozy_builder` module registers, validated and undone
like the player's own edits (design §5.15).

- `tools/<tool>.md`: one file per tool, its description and examples.
- `skills/<skill>/`: workflow skills such as `build-town`.

No game tools yet: the first ones (`build_wall_path`, `build_remove`,
`build_query`, `build_validate`) come with G16.2 walls. Until then the
engine's own tools (`season_get`, `season_set`, `time.*`, ...) drive the
meadow.

`game.json` also lists `mcp` in `content`, because `quat-pack` does not stage
the `mcp` folder although the player requires it (quat-3d#261). Drop `mcp`
from `content` once a pinned SDK ships #261.
