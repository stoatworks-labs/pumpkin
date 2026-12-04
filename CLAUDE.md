# pumpkin

The Test Card's pumpkin patch for Resolume Arena/Avenue, as an FFGL **source**:
`SW Pumpkin` (`PK01`), a jack-o'-lantern on every LED tile, six faces, flickering
candles and blinks, winks and chomps, ported from `~/Projects/video/test-card`.
C++/GLSL, CMake MODULE → universal `.bundle` (macOS) + Windows `.dll`. MIT.
Bundle id `com.stoatworks.ffgl.pumpkin`.

Read `AGENTS.md` before touching the port (`Lantern.cpp`, `Random.h`), the
geometry table (`Geometry.cpp`) or the painter (`Shaders.cpp`).

## Commands (CMake)
- Configure: `cmake -B build -DCMAKE_BUILD_TYPE=Release`
- Fast dev build: add `-DCMAKE_OSX_ARCHITECTURES=arm64`
- Build: `cmake --build build`
- Install to Resolume: `cmake --install build` (never from `~/Projects`)
- Render: `./build/pktest --out /tmp/patch.png` (the defaults, 5 s in)
- All six faces close up (docs/faces.png): `./build/pktest --out /tmp/faces.png --size 960x540 --set "Tile Width=320" --set "Tile Height=270" --set Seed=69 --frames 133`
- List parameters: `./build/pktest --list`
- Set anything by name: `./build/pktest --set "Seed=7" --set "Background=None"` (options by name or index)
- Keep the alpha (Background None as a transparent PNG): add `--alpha` to `--out`.
  Without it `--out`, `--pipe` and `--film` multiply colour by alpha (None as over
  black); `--alpha` writes the output as it is (straight alpha, from v0.1.1)
- As video: `./build/pktest --pipe --frames 1800 --size 1280x720 --script cues.txt | ffmpeg -f rawvideo -pix_fmt rgba -s 1280x720 -r 60 -i - out.mp4`
  A cue line is `frame  Parameter Name  value` (`#` starts a comment). A standard
  control is linear between keys; an option, boolean or integer steps. Frame *n*
  is clocked at n / `--fps` (60). An unknown name or an unparsable value exits 2.
- A draft of the fleet gate's expectation: `./build/pktest --expect`.
- Regenerate the test card's fixtures: `node tools/fixtures/testcard.mjs [path-to-test-card]`
  (needs Chrome; writes `tools/fixtures/testcard.txt`, `renders.txt` and the PNGs).

## Verify
- Everything: `tools/verify.sh` (a few minutes: reserved words, no trig in the GLSL,
  glslc, fresh universal build, the bundle through lipo/plist/codesign/oxbow
  probe+selftest, every check on the GPU and again on the software renderer, the
  offline set, the `--pipe` contract, the negative controls, the mutants, the sweep,
  the bench). Point it at oxbow with `OXBOW=/path/to/oxbow` (without one the oxbow
  step is skipped, not failed). It runs `--glstate` on the GPU and the software
  renderer and `--diag` alone, then the kit's "Arena presets" step.
- **Against the test card**: `--port` (no GL: hash, rng, faces, timing and drawing
  against its TypeScript's own numbers), `--testcard` (the picture against its own
  painter's, seven renders).
- **The port's shape**: `--linear` and `--smoothing` (no GL).
- **The plugin**: `--tiles`, `--clock`, `--still`, `--glow`, `--resize`; no GL: `--names`.
  `--still` also proves straight alpha on None (laid straight over the page colour it
  is Dark's picture, to 1e-4).
- **The host's GL state** (v0.1.1): `--glstate` (4 checks: a dirtied host state through
  InitGL, two frames and DeInitGL comes back unchanged; the picture over it is the
  clean one).
- **The log** (v0.1.1): `--diag` (2 checks: the first constructor under 2 ms with no
  log folder; InitGL makes it through a path with an apostrophe). **Run it on its own**:
  the log opens once a process, so after any other check it fails.
- One raster only: add `--size WxH`. The software renderer:
  `PKTEST_RENDERER=software ./build/pktest --still --size 320x180`.
- **The checks can fail**: `--negative` (14 wrong models), `tools/mutate.sh` (8 mutants).
- What CI runs: `--offline` and `tools/glslc.sh`.
- No dead controls: `python3 tools/sweep.py`.
- Cost: `--bench`.

## Arena presets
- SW Pumpkin (`presets/arena/Sources/SW Pumpkin/`) has six, all Arena-only (no Preset
  control): Test Card Patch, Scary Faces, Friendly Faces, Still Lanterns, Restless,
  Overlay. Ledger `PK01` (`arena_presets_embed(pumpkin_core … PK01)`).
- **`presets/arena.json` is hand-written.** Edit it, then
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`
  for `presets/arena/**.xml`, compiled in by `cmake/ArenaPresets.cmake`. Commit both.
  Choices by option NAME, looked up in `presets/arena-schema.json`. verify.sh's
  "Arena presets" step fails on stale XML.
- `keep`: Tile Width, Tile Height, Origin X, Origin Y, Seed, Clock. About never carried.
- `presets/arena-schema.json` is `arena_presets.py harvest <worktree>` against a running
  Arena; redo it when a control changes. `check` and `shots` need Arena restarted on
  the new build.
- `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the kit's
  `sync.sh`; edit the master. The constructor calls `installBundled`: writes only inside
  Arena/Avenue, once per process, never deletes, so keep preset names stable.
- Any native build of the plugin class outside CMake needs the installer or a stub
  (the demo crosscheck links `demo/tools/crosscheck/arena_presets_stub.cpp`).

## Notes
- **The port is the test card's arithmetic.** `-ffp-contract=off` on the core: a fused
  multiply-add is an ulp the JavaScript does not make.
- **Tiles count from the origin** (the test card's `ledTiles`); a tile's face is keyed
  on its surface position, its night on its column and row. Integer arithmetic only:
  GLSL leaves `/` and `%` with negative operands undefined (`floorDiv`).
- **Seed n is the test card's Seed n on a span** (`localKey` 0).
- **Clock Wall** is the test card's endless time: seconds since 2026-01-01Z by this
  machine's clock; Speed does not apply to it.
- Every host parameter is 0..1 except Tile Width/Height, Origin X/Y and Seed (real
  integers, pixels and the test card's seed). An option reads back 0..1 whatever its
  count: map by element index.
- No sin/cos/atan in the GLSL (verify.sh greps): the candles' sines are on the CPU in
  double; a rotated ellipse's cos and sin come in with the shape table.
- GLSL reserved words must not be identifiers (including `packed`, `smooth`,
  `sample`); verify.sh greps for the 4.10 list.
- **Straight alpha on None** (v0.1.1): the painter composites premultiplied, as the
  canvas does, then divides by alpha on None only; Resolume reads a source straight.
  Night and Dark are bit-identical to v0.1.0.
- `ScopedGLState` (`GLState.h`) wraps InitGL, ProcessOpenGL and DeInitGL and saves the
  program, both framebuffers, texture units 0-2 and the unpack alignment/row length
  among the rest: ffglex's scoped helpers set those to 0 rather than restore.
- After swapping files to test old code, touch them a second later or delete the
  `.o` files: a same-second restore silently kept the old objects.
- `pumpkin_core` is an OBJECT library: the registration is a file-scope constructor
  nothing references.
- **The glow**: on Night each is clipped at its tile, as the test card's is; on Dark and
  None each pixel takes its own tile's and its eight neighbours' (the tile texture has
  a border of one tile for those off the raster). `--glow` checks the edges don't show.
- `StoatworksAbout.h`, `ATTRIBUTIONS.md`, `.github/FUNDING.yml` and
  `.github/ISSUE_TEMPLATE/` are GENERATED by the backend's sync scripts: never edit them
  here. `docs/USER-GUIDE.md` is the only copy of the guide anyone edits; its PDF and the
  site page come from the website's `scripts/build_guides.py pumpkin` (always name the
  slug).

## Browser demo
- `demo/` is the page at https://pumpkin-demo.stoatworks-labs.com (Cloudflare Worker
  `pumpkin-demo`, a ROUTE on a proxied AAAA 100:: record -- the zone's custom domains are
  full; deleting the record takes the page dark with a green deploy). `deploy.yml`
  redeploys it on a push to main; by hand: `cf-run npx wrangler deploy`. Locally:
  `python3 -m http.server -d demo`.
- `demo/shaders.js` is GENERATED: after changing `source/Shaders.cpp` run
  `python3 demo/tools/check_shaders.py --write`; verify.sh fails on drift, on a piece the
  check does not list, and on a change to how the pieces are joined.
- `demo/port.js` is a hand port of Random.h, Lantern.cpp, Geometry.cpp, Controls.cpp and
  Pumpkin.cpp's CPU half: change it with the C++. `bash demo/tools/crosscheck/crosscheck.sh
  build/pktest` (verify.sh runs it; node, a C++ compiler, the submodule; Chrome for the
  picture) holds it to the test card's numbers, the C++ (tables float for float), its 11
  mutants, and the page's picture to the test card's and pktest's. When the test card
  changes and the fixtures are regenerated, this check moves with them.
- The shader writes straight alpha and the WebGL canvas is premultiplied:
  `demo/pumpkin.js` draws with `blendFuncSeparate(SRC_ALPHA, ZERO, ONE, ZERO)`, which
  is what keeps the page showing what Resolume would. Don't drop it.
- `demo/vendor/` is the shared kit: never edit it; re-vendor from the backend's
  `resolume-demo/kit/` (pumpkin is not on `sync.sh`'s list yet).

## Diagnostics

`source/Diag.{h,cpp}` is a log file only, with no crash handler (this runs
inside Resolume). It records a shader that failed to compile and the GL
vendor/renderer. The folder is made with mkdir(2), never a shell (v0.1.1), at
InitGL; inside Resolume the preset installer's logger may open it first, from the
constructor. `PUMPKIN_LOG_DIR` overrides the folder (`--diag` uses it).

    ~/Library/Logs/pumpkin/pumpkin.YYYY-MM-DD.log
