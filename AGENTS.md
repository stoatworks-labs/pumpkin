# pumpkin — for agents

The why behind the code. `CLAUDE.md` has the commands; this file has the
reasoning, the traps that were actually hit, and what is and is not known.
Built 2026-10-27 in one session, from Allan's one-line request ("a new resolume
plugin that replicates the pumpkin pattern from our test-card suite"). The
pattern is the Test Card's **Pumpkin patch** (`~/Projects/video/test-card`,
`src/patterns/halloween.ts` and `art/halloween.ts`, built 2026-10-21). The
fleet's briefs are `~/Projects/resolume/specs/BRIEF.md` and `BRIEF-ADDENDUM.md`.

Released at **v0.1.0** on 2026-10-27. **v0.1.1** (2026-12-04) adds six Arena-native
presets (below) and the fixes under "Found for v0.1.1" in the traps: straight alpha on
Background None, the host's GL state put back, no shell for the log folder. On macOS
Resolume has only driven it through its REST API (the presets); v0.1.1 on Windows:
Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none.

## The one idea

**Not a pumpkin like the test card's: the test card's pumpkin.** The lantern,
the six faces and their expressions, the candle flicker, which face goes on
which tile and each tile's night are the test card's code, ported line for
line, and the harness holds the port to what the test card's own TypeScript
prints and the picture to what its own painter draws. Nothing was redrawn by
eye. Change the test card's pumpkin and this plugin is out of date until
`tools/fixtures/testcard.mjs` is rerun and the port follows (see "When the test
card changes").

## How a frame goes

1. **Time** (`Pumpkin.cpp`): the host's elapsed time, frame to frame, in double,
   times Speed, into `story` (the unit voted against the wall clock: rosette's
   code via langton). A jump back or over 1 s passes no time. With Clock Wall, t
   is instead this machine's clock in seconds since 2026-01-01T00:00:00Z, which
   is exactly what the test card's live output uses in endless mode
   (`loop.ts`, `endlessTime`), so the two flicker in step on synced machines.
2. **Deal** (`Deal`): the visible tiles, counted from the origin as the test
   card's `ledTiles` counts them, each with its key (`tileKey`: a hash of the
   seed and the tile's surface position), its face (`tileFace`), its night
   (`TILE_NIGHTS[ mod( col + 2 row, 6 ) ]`) and its `TileClock` (the rng draws
   behind its candle and its expressions). Cached until the raster, the tiles,
   the origin, the seed or the faces ticked change.
3. **Candles** (CPU, double): each tile's `lit` (0 if no face, 0.8 if Flicker is
   off, else `candleLevel`) and expression (0 unless a face and Expressions,
   else `expressionLevel`), into an RGBA32F texture, one texel a tile.
4. **Paint** (one fragment pass): each pixel finds its tile in integer
   arithmetic and paints that tile's lantern in the test card's order: night,
   shadow, glow, body, cut walls, candlelit holes.

### The drawing is a table, not GLSL (`Geometry.cpp`)

The lantern is uploaded once as two RGBA32F textures: shapes (8 texels each:
kind, colours, box, ellipse at e = 0 and 1, rotation) and vertices (x, y at
e = 0 and e = 1). The shader is a small generic painter. That keeps one copy
of the drawing (the port's), which the offline checks can see.

- **The canvas smooths almost everything.** `fillShapes` traces every body shape
  with quadratic curves through its edge midpoints, and every `round` hole too.
  A smoothed regular n-gon is, to 3e-4 of its radius at n = 12 (5e-6 at n = 40),
  a circle of radius (cos(π/n) + 1 − sin²(π/n)/2) / 2 — the curve swings between
  the first at the midpoints and the second at the apexes — and smoothing is
  affine, so every `ellipse()` shape is drawn as a true ellipse at that radius.
  The other smoothed lists (stem, leaf, tendril, happy mouth) are flattened,
  each quadratic into enough pieces for 0.1 px at a pumpkin 4096 px wide.
  `--smoothing` samples the canvas's curve exactly and measures both.
- **Every vertex is linear in the expression** (scaled radii, a lens's
  bulge, a jaw scaled about a fixed point, a hole scaled about its wall's
  centroid, which moves linearly too; smoothing is linear in its control
  points), so the table stores e = 0 and e = 1 and the shader mixes per tile.
  Flattening uses one step count for both ends (the larger), or they would not
  pair up. `--linear` checks the port at three e and the table at two.
- **Coverage** is the box filter of a pixel over a signed distance: a fill is
  `clamp( 0.5 - d / px )`, a stroke the overlap of the pixel's footprint with
  the band either side of its line (right for strokes thinner than a pixel,
  as the ribs' 0.012 is on any pumpkin under 83 px). Ellipse distance is first
  order (|u| − 1 over its gradient), exact on the curve.
- **Compositing** is premultiplied "over" in the stored values, as a canvas
  composites; gradients interpolate unpremultiplied, as the canvas's do.
  `mix()` rounds to whole code values, so the shader's `mixHex` does too.
  **The output on None is then unpremultiplied** (from v0.1.1; `acc.rgb / acc.a`,
  clamped, only when Background is None and alpha > 0), because Resolume reads a
  source as straight alpha. Night and Dark are opaque and left exactly as painted
  (bit-identical to v0.1.0).

## Would this hold on another rasteriser, at another raster?

- `--port`, `--linear`, `--smoothing`, `--names`: no GL; CPU doubles. Exact or
  1e-12 (the same operations in the same order; only libm's sin/cos and V8's
  may differ, by an ulp). Raster-free.
- `--testcard`: holds at every render's own raster (320x180 to 1280x720, tiles
  40x45 to 320x270) on this Mac's GPU and on Apple's software renderer. Its
  tolerances are rasteriser differences, not fitted numbers: Skia's coverage and
  this shader's differ along every edge, and Skia rounds to 8 bits per shape.
  Measured: mean 0.24–0.81 codes, 0.001–0.10% of pixels over 24 codes out (all
  edges), flat areas within 1–2 codes but for 1 pixel in 180,000 (14 codes,
  beside a junction of rib strokes, where the card's 3x3 block is flat and an
  edge here lands a fraction of a pixel over). A Mesa or Windows rasteriser
  would have to be measured; nothing here depends on GPU-specific behaviour.
- `--tiles`: exact (8-bit corners; a whole-tile move bit for bit on the GPU).
- `--glow`: a ratio of steps on the same picture (the boundary against 2-3 px
  in), at 1280x720 and 320x180, the same on the software renderer; the 0.001 is
  a quarter of an 8-bit code.
- `--still`, `--resize`, the whole-tile move: exact on the GPU. **Apple's
  software renderer does not repeat a draw bit for bit**: two draws of the same
  frame in one context differ by a float ulp or two (1.5e-8 measured). The
  addendum saw it across contexts; here it is within one. These comparisons
  allow 1e-6 on the software renderer only (`compare()`), far above that and
  far below one 8-bit code.
- `--clock`: doubles; per frame to 1e-6 s.
- `--still`'s straight-alpha check (v0.1.1): None composited straight over the page
  colour against Dark, within 1e-4 (measured 1.2e-7; v0.1.0's premultiplied output
  was 0.24-0.25 out). Both pictures from the same rasteriser, so raster-free.
- `--glstate` (v0.1.1, 4 checks): state is API, not raster: every saved item compared
  exactly after InitGL, two frames and DeInitGL over a dirtied host state; the
  picture over that state against a clean one, 0 values different, at the raster
  given. Runs on the GPU and the software renderer.
- `--diag` (v0.1.1, 2 checks): no GL; the first constructor under 2 ms (0.013 ms)
  with no log folder, then InitGL makes `<tmp>/Allan's Mac/logs` (set through
  `PUMPKIN_LOG_DIR`) and logs to it. **Must run in its own process**: the log opens once a
  process, so it fails if anything has opened it first.

## Traps hit

- **FMA contraction broke the port.** arm64 clang fuses `lo + (hi − lo) * r()`
  into one rounding; JavaScript rounds twice. A candle's frequency was an ulp
  out, which is 1e-7 of brightness by t = 3.15e8 s. `-ffp-contract=off` on the
  core (CMakeLists.txt); `--port`'s far times are what saw it.
- **A float clock's error telescopes.** The first `--clock` summed 2 s of
  frames at 499 million ms; 2 s is 64 of a float's 1/32 s steps there, so the
  float clock's errors cancelled and its negative control passed. It now checks
  every frame (langton's shape).
- **The harness ran faster than a host,** so the seconds/ms vote never settled
  until the first frames were paced in real time (langton's).
- **A host's clock is never negative.** A scrub check that went below 0 fell
  through to the wall-clock fallback; it starts 20 s in.
- **The glow reaches every corner of a square tile** (1.1 pumpkins across), so
  "Background None is clear somewhere" needs wide tiles.
- **The test card clips each glow at its tile's edge**, and the first build did
  too on every background. On Night the tiles' own colours hide the line; on Dark
  it was a step of up to 8 code values and on None a faint orange square round
  every carved tile over the clip (found writing the guide). The test card has
  no Dark or None, so there is nothing to match there: on those two each pixel
  now takes the glows of its own tile and its eight neighbours (a glow reaches
  at most 0.61 of a tile into the next), and the tile texture carries a border
  of one tile for the neighbours off the raster. Night is unchanged, and
  `--testcard` still holds it. `--glow` measures the step across tile edges
  against the glow's own gradient 2-3 px either side: 0.0009 against 0.0011,
  where the clipped glow (its negative control) steps 0.087.
- **Node 26 has no TypeScript transform mode.** `stripTypeScriptTypes` only
  strips; `idle/gl.ts` has parameter properties, so the fixture script skips
  what it cannot strip and builds the paint env inline (env.ts imports the idle
  savers). The pumpkins import nothing that needs a compiler.
- **A blink is brief.** At most instants only a few faces are mid-way, so the
  sweep reads Expressions at the moment the fixture script found busiest for
  those tiles (seed 7, 6.2 s), not at its usual 160 frames.

### Found for v0.1.1

Each was a real defect, and each new check fails on v0.1.0's code (the fix agent
swapped the old sources back in and ran them).

- **Background None was premultiplied; Resolume reads a source as straight alpha.**
  So every half-clear pixel, the glow and the soft edges round each pumpkin, was
  composited too dark over the layers below. The painter now divides by alpha on
  None (above). `--still` proves it: None laid straight over the page colour must
  be Dark's picture (v0.1.0: 0.25 out; now 1.2e-7).
- **The host's GL state was not the host's.** InitGL changed the vertex array, the
  array buffer and unit 3; a frame changed the program, the read framebuffer and
  units 0-3 (ffglex's scoped helpers set to 0 rather than restore).
  `ScopedGLState` (`GLState.h`) now also saves the program, both framebuffers,
  units 0-2 and the unpack alignment and row length, and wraps InitGL and DeInitGL
  as well as ProcessOpenGL. `--glstate` dirties everything first and compares.
- **The log folder was `std::system( "mkdir -p '...'" )`**: a fork and a shell in
  the host's process, and a quote in the path ended the shell's quoting, so no
  folder and no log. `Diag.cpp` now makes each component with mkdir(2). `--diag`
  makes it through a path with an apostrophe (`PUMPKIN_LOG_DIR`). The first constructor is quick and,
  outside Resolume, touches no disk; inside Arena or Avenue the first one runs
  `installBundled` (the presets), whose logger (`presetLog`) calls `diag::init`
  itself so its line is not lost.
- **After swapping files to test old code, touch them a second later or delete
  the `.o` files.** A restore within the same second as the build kept the old
  objects silently, so the "new" run was the old code.
- **The demo canvas is premultiplied.** The shader now writes straight alpha, so
  `demo/pumpkin.js` draws with `blendFuncSeparate(SRC_ALPHA, ZERO, ONE, ZERO)`:
  the colour multiplied by alpha on the way in, as Resolume's compositor does.
  Take that out and the page's None is too bright at every soft edge.
- **Any native build of the plugin class needs the presets.** `Pumpkin.cpp` calls
  `installBundled`, so `printer.cpp` in the demo's crosscheck links
  `demo/tools/crosscheck/arena_presets_stub.cpp` in place of the installer and the
  compiled-in XML. Another out-of-tree build will need the same.

## What `localKey` means here

The test card keys a tile on `hash( seed, x + view.x, y + view.y, localKey )`.
`localKey` is 0 on a spanned surface and an output's own number otherwise.
The plugin has one surface and uses 0, so **Seed n here is the test card's
Seed n on a span**. An unspanned test card output (localKey ≠ 0) deals a
different patch for the same seed; the README says so.

## When the test card changes

1. `node tools/fixtures/testcard.mjs` (it reads `~/Projects/video/test-card` by
   default and says which commit; Chrome must be installed).
2. `pktest --port` and `--testcard` say what moved. Follow it in
   `Lantern.cpp` (art and timing), `Random.h`, the colours in `Pumpkin.cpp`'s
   anonymous namespace and the painter order in `Shaders.cpp`.
3. If a face gains a non-linear movement, `--linear` fails: the table would
   need more than two ends.

## Verified, and how

`tools/verify.sh` on this Mac (Apple Silicon), 2026-10-27, all green: the
universal build (no warnings outside the SDK), lipo, plist, ad-hoc codesign,
`oxbow probe` (SW Pumpkin, PK01, source) and `oxbow selftest` (120 frames);
every check on the GPU and on the software renderer; `--offline`; the pipe
contract; 14 negative controls, 14 caught; 8 mutants, 8 caught (two GLSL in the
painter, one in the row flip, the hash's shift, the blink's length, a hole's
ellipse, the smoothing radius, the steady candle); 16 controls swept, none dead.

The Arena gate on win-lab, 2026-10-27, on a842a1c's Windows zip (the first
MSVC build compiled clean): Arena 7.27.1 on llvmpipe, 9 passed, 0 failed.
SW Pumpkin registers as PK01, a source; its 21 controls match name, order,
type, range and default; it renders; 14 controls live, Clock and Expressions
inconclusive (a time and a brief blink, on a moving patch). Expectation:
`~/Projects/resolume/plugin-bench/arena/expect/pumpkin.json`, which holds
Flicker and Expressions off for every still-picture control.

### Added for v0.1.1 (2026-12-04, same machine)

`tools/verify.sh` all green against a fresh universal build (log:
`verify20-pumpkin.log`). New: `--still` now proves straight alpha (8 checks on the
GPU, 4 on the software renderer); `--glstate` (4 checks) on the GPU and the software
renderer; `--diag` (2 checks) alone, in its own process. Still 14 negative controls,
8 mutants and 16 controls swept, none dead. That run **skipped the oxbow step** (no
oxbow binary at the path verify.sh looks in). Its "Arena presets" step found the
XML current: see *Arena-native presets*.

- **Straight alpha.** None over the page colour is Dark's picture within 1.2e-7 at
  1280x720 and 320x180 (v0.1.0: 0.25 and 0.24 out).
- **GL state.** InitGL, two frames and DeInitGL hand every saved item back, and
  the picture drawn over a dirtied state is the clean one (v0.1.0: InitGL changed
  3 items, a frame 6).
- **Diag.** The first constructor 0.013 ms, no log folder; InitGL makes the folder
  through a path with an apostrophe and logs to it (v0.1.0: no folder, no log).
- **Bench** (M4 Max shared with other work): 0.68 / 0.84 / 1.71 ms at 720p / 1080p
  / 4K on 168 px tiles, 10.56 ms at 4K on 16 px. v0.1.0's code measured alongside
  gave 0.68 / 0.84 / 1.64 and 9.97, so the rise from the README's old 0.44 ms is the
  machine's load, not this release.
- **In Arena 7.29 on macOS**, through its REST API: the plugin loaded, all six
  presets are listed and each recalls exactly (`arena_presets.py check`), and each
  was drawn there as a still on a test picture (`arena_presets.py shots`, contact
  sheet `shots20/pumpkin/contact-sheet.jpg`). None was checked moving.

## Assumed, not verified

- **In Resolume on macOS, only driven through REST.** v0.1.1's presets were
  checked in Arena 7.29 (above); straight alpha, `ScopedGLState` and the log
  folder are proven by the harness, not watched in Arena. oxbow is a real FFGL
  host that is not Resolume. On Windows only the Arena gate's llvmpipe has run
  it (v0.1.0); v0.1.1 on Windows: Arena 7.27.1 on win-lab (Mesa llvmpipe) loaded it with every control as declared and listed and recalled all 6 presets exactly; the gate passed 9 checks and failed none.
- That Resolume's composition texture shows 8-bit sRGB-encoded values as the
  canvas does: the comparison is in stored values, like everything in the fleet.
- That Chrome's software canvas is the test card's picture. Its Download PNG
  on a GPU canvas may differ from the fixtures by a code or so at edges.
- The Wall clock agreeing with a test card on another machine needs both
  clocks synced (NTP): the plugin reads the system clock, nothing more.

## The browser demo (2026-10-28)

`demo/` is <https://pumpkin-demo.stoatworks-labs.com>, built to the fleet's
`resolume-demo` kit rules (`~/Projects/resolume/specs/DEMO-BRIEF.md`) in the 2026-10-28
demo sweep, from slipstream's and graticule's pages. What a reader of it must know:

- **The shader is the plugin's.** kCommon, kQuadVertex and kPatchFragment plus kVersion,
  spliced by `demo/tools/check_shaders.py --write` into `demo/shaders.js` and compared
  character for character; it also fails on a piece it does not list and on a change to
  the join on either side (`Assemble()`, InitGL's two stages, `demo/pumpkin.js`'s copy).
  It compiles in WebGL2 as spliced (ANGLE on Metal, M4 Max; and SwiftShader): RGBA32F
  textures read with texelFetch need no extension.
- **The CPU half is a port** (`demo/port.js`, no GL, no DOM): Random.h, Lantern.cpp,
  Geometry.cpp, Controls.cpp, the constructor's declarations and ProcessOpenGL's CPU half
  (the clock, the deal, the tile texels, the uniforms). `demo/pumpkin.js` is the GL half.
  `demo/tools/crosscheck/crosscheck.sh` (verify.sh runs it, about two minutes) holds it:
  - `port.mjs`: the port against `tools/fixtures/testcard.txt` with `pktest --port`'s
    measures. **Identical**: 6 hashes, 25 rng draws, 450 keys, 2,250 faces, 48 candles and
    blinks to ten years, 9,576 points of 472 shapes.
  - `printer.cpp` (the plugin's own code, built `-ffp-contract=off`, the declarations read
    through the FFGL SDK's getters as a host reads them) against `run.mjs` (the port),
    5,383 lines: the declarations, every key, face and night, the conversions, and the
    shape and vertex tables **float for float** (1,856 and 5,120). Doubles within 1e-12;
    727 of 32,572 differ in the last bit or two (V8's sin, cos, hypot and pow against
    Apple's libm). No libm replay as slipstream's has: the GPU's floats are identical
    without it, and pktest --port's own tolerance is 1e-12.
  - 11 one-line mutants of the port (hash, rng, holes, blinks, candles, nights, smoothing,
    flattening, curves, Speed, the deal), all caught.
  - `pictures.mjs`: `render.html` (the page's renderer alone, at a story time set
    outright) in headless Chrome, on the GPU and on SwiftShader, against the test card's
    seven pictures with `pktest --testcard`'s measures (mean 0.240 to 0.813 codes, the
    plugin's own range) and against `pktest --out` at the same settings, Dark and None
    too: 6 of 4,032,000 pixels differ (GPU), 144 (SwiftShader), by one code value at most;
    None's alpha within one. Negative controls: a quarter second early, the next seed.
- **Decided without asking**: integers are number fields (graticule's answer); the About
  block is off the panel; the Clip picker, "Use my own…" and **Restart** are removed
  (Restart sends the host clock to 0, which the plugin treats as a scrub: no time passes,
  so it would visibly do nothing); the clock's seconds-or-milliseconds vote is not ported
  (the page sends seconds and says so, as pktest's `SetClockScaleForTest( 1.0 )` does);
  the harness's test hooks are not ported (`GlowClippedForTest` is sent as 0).
- **Differences, all said on the page**: the CPU half is a port and how it is checked; no
  clip, no file, no Restart; the page's clock and the browser's Wall clock; integers and
  the About block; in Resolume on macOS only through REST (updated for v0.1.1), and the
  page's picture measured on one Mac.
- **v0.1.1: straight alpha on the page too.** The shader is the plugin's, so it now
  writes straight alpha on None; the WebGL canvas is premultiplied, so
  `demo/pumpkin.js` wraps the draw in `blendFuncSeparate(SRC_ALPHA, ZERO, ONE, ZERO)`
  (colour times alpha, alpha as is) and turns blending off again. That blend is what
  keeps the page showing what Resolume would. The crosscheck's `printer.cpp` links
  `arena_presets_stub.cpp` for the constructor's `installBundled`. The Arena presets
  are Resolume's menu, not a control: the page has none.
- **Verified headlessly** (cdpshot's Chrome, console and Log events collected): no console
  errors; playing moves, Pause holds bit for bit, Step moves a frame; Seed, Background
  None (over the checkerboard), every face unticked and 320 x 270 tiles each change the
  picture; `?embed=1` shows the output only; no horizontal scroll at 390 px.
- **Live** needs the proxied AAAA 100:: DNS record for `pumpkin-demo` (the zone's custom
  domains are full; `wrangler.toml` has a ROUTE), and `deploy.yml` needs the repo's
  `CLOUDFLARE_API_TOKEN` secret and `CLOUDFLARE_ACCOUNT_ID` variable. The live page logs
  one console error that is not the page's: the zone's injected challenge script,
  blocked by `script-src 'self'`, as on every `*-demo` host.
- `stoatworks-backend/resolume-demo/sync.sh` does not list pumpkin yet: add it, or the
  vendored kit here is one nothing checks.

## Arena-native presets (v0.1.1)

Six presets in Resolume's own preset menu, under Sources > SW Pumpkin, written by the
fleet kit (`~/Projects/infrastructure/stoatworks-backend/resolume-presets/`): Test
Card Patch (the defaults), Scary Faces (Fierce and Sly), Friendly Faces (Happy,
Surprised, Goofy), Still Lanterns (Flicker and Expressions off), Restless (Speed
0.75, which is 2x) and Overlay (the defaults on Background None, the only one that
is transparent). Every one sets the six faces, Flicker, Expressions, Speed and
Background; all but Restless at Speed 0.5 (1x), all but Overlay on Night. Ledger
keyed `PK01`.

- **There is no Preset control, so every preset is Arena-only and
  `presets/arena.json` is written by hand.** Edit it, then run
  `python3 ~/Projects/infrastructure/stoatworks-backend/resolume-presets/arena_presets.py build <worktree>`,
  which writes `presets/arena/**.xml`. `cmake/ArenaPresets.cmake`
  (`arena_presets_embed(pumpkin_core … PK01)`) compiles that in, so commit both:
  the build needs nothing but CMake.
- **verify.sh's "Arena presets" step** runs the kit's `build . --check`, which fails
  on stale XML: rebuild after touching `arena.json`. Without the backend checkout the
  step is skipped, not failed.
- **Choices are written by option NAME** ("Night", "None"), looked up in
  `presets/arena-schema.json`'s stored values, never by position.
- **`keep` (no preset touches them):** Tile Width, Tile Height, Origin X, Origin Y
  (framing, matched to the wall), Seed (which face goes where) and Clock. The About
  block is text and buttons: never carried.
- **Against a running Arena:** `arena_presets.py harvest <worktree>` re-reads the
  control list into `presets/arena-schema.json` (redo it when a control changes);
  `check` and `shots` need Arena restarted on the new build, because it reads the
  preset folder once, at startup.
- **The install:** the constructor calls `installBundled` once per process, only
  inside Arena or Avenue. It replaces only a preset it wrote and the user hasn't
  edited, and never deletes one, so a renamed or dropped preset stays on users'
  disks: keep the names stable. `STOATWORKS_ARENA_PRESETS=off` stops it.
  `source/ArenaPresets.{h,cpp}` and `cmake/ArenaPresets.cmake` are vendored by the
  kit's `sync.sh`: fix the master, never here.
- In Arena 7.29 on macOS all six were listed, recalled exactly and drawn as stills,
  never watched moving.

## Not done, open

- No OpenFX port, and no Preset control (the six presets are Arena-only). The user guide is
  `docs/USER-GUIDE.md`; its pictures are `pktest` renders, and the None panel is
  `pktest --alpha` (straight alpha, as PNG wants) laid over the middle of a frame
  of Resolume's FogAndDust_3 demo clip.
- `StoatworksAbout.h`, `ATTRIBUTIONS.md`, `.github/FUNDING.yml` and
  `.github/ISSUE_TEMPLATE/` are GENERATED by the backend's sync scripts (registered
  2026-10-27, backend 986dc6ca): never edit them here.
- 16 px tiles at 4K cost 9.8 ms a frame (32,400 lanterns, each candle's three
  sines on the CPU each frame): fine at the default 168 px (1.6 ms at 4K).
- **On None a carved patch tints the whole clip a little**: the glows overlap
  (alpha never below 0.15 between 160 x 180 tiles). Plain pumpkins leave it
  clear. There is no control for the glow's strength; one would be the obvious
  v0.2 addition if anyone lays it over footage.
- Beat sync (a blink on the beat, candles that flare on a kick) was not asked
  for and is not here.
- The test card's other per-tile and Halloween patterns (the hamsters, the
  spooky forest, the haunted house) would port the same way.
