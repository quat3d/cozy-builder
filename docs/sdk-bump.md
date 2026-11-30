# Bumping the quat-3d SDK

The game builds against one released quat-3d SDK, pinned in
[`engine.lock`](../engine.lock): the version and the SHA-256 of the Linux,
Windows and macOS archives. A bump is a small PR of its own: the new pin, the
API spellings it changes, and nothing else.

## Steps

1. **Pin the release.** On a branch named `sdk/v<version>`:

   ```sh
   scripts/sdk-bump.sh 0.2.0 --diff /tmp/sdk-0.1.0-0.2.0.diff
   ```

   This downloads the three archives of release `v0.2.0` from
   `github.com/quat3d/quat-3d/releases`, hashes them, and requires each hash
   to equal the asset `digest` that GitHub publishes for the release. It then
   rewrites `engine.lock`. Nothing from the archives runs. A session that
   cannot reach the GitHub API can hash the downloaded archives into
   `engine.lock` by hand; CI's `scripts/sdk-bump.sh --verify` then makes the
   digest check before anything merges. `--diff` writes the
   unified diff of the installed engine headers (`include/engine/`) from the
   old pin to the new one, and says whether the SDK now defines
   `quat_add_game_module()` (G17.1). Set `GITHUB_TOKEN` to avoid the
   anonymous API rate limit.

2. **Fix the spellings.** Every engine name the game uses is in
   [`src/cozy/engine_api.hpp`](../src/cozy/engine_api.hpp) (released API) or
   [`src/cozy/engine_modules.hpp`](../src/cozy/engine_modules.hpp) (items
   not released yet, each line naming its engine item). Walk the header diff and
   the engine's `CHANGELOG.md` "Breaking" notes, and fix the spellings there.
   When an item ships, move its spellings from `engine_modules.hpp` into
   `engine_api.hpp` and drop its "not final" comment. Game code outside those
   headers should not change.

3. **Data formats.** Check `game.json`, `assets/input/actions.json` and the
   scene files against the new release's docs (`docs/game-packaging.md`,
   `docs/input.md`, `docs/remote-control.md` in quat-3d at that tag). The SDK
   tests (`tests/sdk/`) parse all three with the engine's own strict parsers,
   so a format change fails there with the field's path.

4. **Build locally** against the new SDK:

   ```sh
   sdk="$(scripts/sdk-fetch.sh host .sdk/quat3d)"
   cmake -S . -B build-sdk -G Ninja -DCMAKE_BUILD_TYPE=Release \
     -DCMAKE_TOOLCHAIN_FILE="$sdk/lib/cmake/quat3d/quat3d-toolchain.cmake" \
     -DCOZY_REQUIRE_ENGINE=ON -DCOZY_WARNINGS_AS_ERRORS=ON
   cmake --build build-sdk && ctest --test-dir build-sdk --output-on-failure
   ```

   `.sdk/` is gitignored; delete it before fetching another version (the
   fetch refuses an existing destination).

5. **Open the PR** titled `[G16.<n>] Bump quat-3d SDK to v<version>`. CI
   repeats the digest check (`scripts/sdk-bump.sh --verify`), builds and tests
   on all three OSes, packages with the SDK's `quat-pack`, smoke-tests each
   package, and captures the Linux screenshots. Note any engine asks the bump
   surfaced in the PR body.

## Feature checks instead of version checks

New engine capabilities switch on by what they add, not by the version
number: [`cmake/CozyEngine.cmake`](../cmake/CozyEngine.cmake) sets
`COZY_HAVE_GAME_MODULES` when the SDK defines `quat_add_game_module()`
(G17.1), and only then builds the native module and `cozy-builder` player.
Game logic never tests versions with `#ifdef`.

## Toolchains

The SDK is static C++ without an ABI promise. Use its toolchain file, which
selects clang 18 with libc++ on Linux, MSVC v14x (at least the SDK's
version) on Windows, and Apple clang on macOS. `find_package(quat3d)` refuses
a mismatched compiler with a message naming the expected one.
