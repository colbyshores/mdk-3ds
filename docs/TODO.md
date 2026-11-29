# TODO

Open items from the owner's console testing, written so an agent with no other context can pick one
up. Everything under "Possible causes" and "Leads" is a hypothesis until measured. Facts are marked
as such, with where they came from.

State this list was written against: local `main` `156f9937`; the owner's latest CIA was built from
`06e30b56` (same game code).

## Read first

- `AGENTS.md`: the binding contract. In particular: plain C-with-classes (section 10: no virtual,
  templates, exceptions, `std::function`, `assert`), ARM11 rules (sections 1-5), 3DS platform rules
  (section 11, P1-P10: emulator on `DISPLAY=:99` only, hardware runs through `hw_cycle.sh`).
- `SPEC.md` section 7 (3DS backend), 7.7 (memory budget), 15 (references and ground rules). Upstream's
  C++ (git remote `origin`, branch `main`, read-only, never push to it) is the behaviour reference. A
  deliberate divergence goes in its own commit with an entry in `docs/DIVERGENCES.md`.
- Owner rules: one code path for Old and New 3DS; no complexity without measured gain; fix root
  causes, no per-room band-aids; never modify `MDK/` (game data); push, upload to the console or move
  to another branch only when the owner asks; every piece of work gets a `docs/WORK_LEDGER.md` entry.
- The main checkout's working tree holds someone's uncommitted work: do not touch it. Work in a new
  `git worktree` under `.claude/worktrees/`. Never copy `build*/` folders between worktrees.

## Build and check

```bash
export MDK_DATA_DIR=<repo>/MDK DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
cmake -S . -B build-linux && cmake --build build-linux -j     # must be 0 warnings
make -C tests/scripts test      # slow (up to about an hour)
make -C tests/formats
tools/check.sh                  # all gates
make -C mdk_3ds -j$(nproc)      # player .3dsx
make -C mdk_3ds cia             # production CIA (banner/v3 is built in)
```

Run heavy jobs at `nice -n 19 ionice -c2 -n7`. The hardware harness (`hw_cycle.sh`, `AUTOQUIT`,
`CAPTURE`, `PROFILE`, `AT=`, `WALK=` flags) is not on `main`; see `AGENTS.md` P10 for the branches.
Take pictures with the game's own frame readback, never ATM screenshots (they preceded hard hangs).
Evidence folders under `.git/mdk-review/` are local to this machine, not in git.

---

## 1. Crash: the CIA runs out of main memory in LEVEL6 (highest priority)

- [x] Fix. **Done 2026-11-29 (`fix/todo-level6`, merged d52b3b7e; `docs/WORK_LEDGER.md`).**
  Attributed on Linux with massif; the pose caches are held to a 1 MiB cap, least recently used
  first, and the object layouts go with their arena's palette (`game/play_memory.h`). **Verified
  on the owner's New 3DS (CIA of 1bcbb80d, 2026-11-29):** LEVEL6 played to its end (OLYM_10,
  special_event, saved, level 3 loaded), 62,045 frames, no crash; main heap at most 25.3 MB
  (COLYM_7, where the old build ran out at 31.36 MB) of 33.4 MB. Not done: a PROFILE run for the
  eviction and rebuild cost.

### Facts

- Owner's New 3DS, CIA build `06e30b56`, 2026-11-28, second crash. Log:
  `.git/mdk-review/crash2-2026-11-28/mdk.log` (the second session in the file). It ends
  `mem[OOM]: cap=33431552 ... used=31358480` then `FATAL: operator new failed -- the main heap is
  exhausted`, shortly after closing the pause menu (a HOME/sleep wake was logged just before) in
  OLYM_8.
- Main heap in use (`mem[...] used=`), same session, in order:

  | point | used bytes |
  |---|---|
  | level-data | 7,737,848 |
  | arena-view | 10,641,680 |
  | arena-space | 20,930,264 |
  | loop (play starts) | 20,629,816 |
  | arena OLYM_1 | 20,683,360 |
  | COLYM_1 | 22,711,744 |
  | OLYM_2 | 23,123,576 |
  | COLYM_2 | 23,547,640 |
  | OLYM_3 | 24,731,528 |
  | COLYM_3 | 26,028,624 |
  | OLYM_4 | 25,863,824 |
  | COLYM_4 | 26,939,960 |
  | OLYM_5 | 27,063,920 |
  | COLYM_5 | 27,119,936 |
  | OLYM_6 | 27,640,832 |
  | COLYM_6 | 28,191,232 |
  | OLYM_7 | 28,541,040 |
  | COLYM_7 | 30,521,208 |
  | OLYM_8 | 30,308,400 |
  | OOM | 31,358,480 |

  Linear (GPU) memory was not short (6.6 MB free at the crash).
- The CIA runs in the 64 MiB mode (`mdk_3ds/cia/mdk.rsf`: `SystemModeExt: Legacy`), the same budget
  as an Old 3DS: 30 MiB linear (`platform/heap_split_policy.h`), the rest (about 33.4 MB) main. A
  `.3dsx` on a New 3DS gets a 96 MiB main heap, which hides this.
- First crash (build `8251b406`, log in `.git/mdk-review/crash-2026-11-28/`): the same failure in
  OLYM_7. Its crash dump 42 is a secondary fault in the sound thread during the abort, not a second
  bug.
- Already fixed (`8968b7ba`): removed script objects (bolts, missiles, explosions) were kept in a
  deque for the whole level. `scripts/object_list.h` and `ScriptRuntime::reclaimRemoved` free them
  now. That was part of the growth, not all.
- A scripted tour of 13 arenas on the Old 3DS, twice, showed the first visit adding about 5 MB and
  the second lap staying between 24.6 and 25.9 MB. So growth comes from content seen for the first
  time, and it is never released. The owner's route reached 30.5 MB with combat.

### Leads (not traced)

Per-arena or per-model containers that only grow during a level (released at the next level load):

- `mdk_core/src/scripts/script_runtime.h`: `modelCache_` (global models), `animations_` (filled in
  `script_runtime_objects.inc` about line 132), `itemsAnimations_`, `bsps_` (one BSP per arena, built
  in `script_runtime_objects.inc` about line 8), `arenas_` / `ArenaState`, `materialNames_`,
  `boxModels_`.
- `mdk_core/src/scripts/pose_cache.cpp`: the globals `g_restPoses` and `g_baked` (every animation
  frame of every model drawn, as vertex lists). Only `forgetPoseCaches()` (level load) clears them.
  Likely the largest, but unmeasured.
- `mdk_core/src/game/object_view.h`: `layouts_` and the other per-model maps.
- `mdk_core/src/render/surface_cache.h`: `textures_`, `palettes_`, `replacementLooked_`;
  `releasePalette` is called only from `game/arena_views.cpp` (about lines 279, 501).
- Arena parsed data and sounds held by the arena streaming (`docs/ARENA_STREAMING_SPEC.md`,
  `docs/3DS_ARCHITECTURE.md`).
- `game/kurt_cover.cpp` already drops trees of arenas no longer drawn: probably not it.

### How to approach

1. Reproduce cheaply on Linux: headless run of LEVEL6 walking arena to arena, logging heap use at
   each arena change; use massif or a counting allocator to attribute bytes to containers. The 3DS
   logs `mem[arena NAME]` on every arena change (`main_3ds.cpp`, `platform/heap_probe_3ds.cpp`).
2. Decide what may be released when an arena leaves the streaming window, and what must persist
   because script state depends on it (anything the scripts or a save refer to by pointer:
   `Model*` and `Bsp*` addresses are documented as stable). Compare with upstream's lifetimes.
3. Acceptance: a full LEVEL6 playthrough route on an Old 3DS (or the CIA) with the main heap
   bounded, a stated peak and margin; no frame hitches added (releases must not stall core 0);
   gameplay goldens unchanged; a regression test.
4. Do not "fix" it by requesting 124 MiB (`SystemModeExt`): the Old 3DS cannot have it.

---

## 2. LEVEL6 mirrors look like 8-bit indexed colour (owner: a regression)

- [x] Investigate and fix. **Done 2026-11-29 (branch `fix/todo-level6`, `docs/WORK_LEDGER.md`):**
  cause 1 -- the faces were not de-dithered. The panorama is now blurred like the sky before the
  faces are cut (`MIRROR_SETTINGS` v2). Old 3DS readbacks before/after in
  `.git/mdk-review/todo-level6-2026-11-29/mirror/`; `MirrorBakedCubes` checks the de-dither.
  Awaiting the owner's look on the New 3DS.

### Facts

- Owner, 2026-11-28: the mirrors now look like 8-bit indexed colour rather than the ETC1 versions.
- Design: LEVEL6 has 5 mirror "row shifts"; each is a cube map. Build time:
  `mdk_3ds/tools/arena_etc1/arena_tex_export.cpp` (about line 145) writes six 512x512 RGB faces from
  the level's mirror panorama using `mdk_core/src/render/mirror_cube.{h,cpp}`;
  `mdk_3ds/tools/arena_etc1_convert.py` (`convert_mirrors`, `encode_mirror_face`, about line 353)
  encodes them with `tex3ds -f etc1 -q high` into `orig/mirror/level<L>_<shift>.bin`;
  `mdk_3ds/tools/stage_romfs.sh` (about line 239) stages them.
- Run time: `mdk_3ds/src/level_load_3ds.cpp` `buildMirrorCubes3ds` / `bakedMirrorCube` reads them; a
  missing or stale file (header stamp from `mirrorPanoramaStamp`) falls back to 128x128 RGB565 cubes
  built from the paletted panorama. Upload:
  `render/c3d/05_resources.inc` (`mdk_render_create_mirror_cube`,
  `mdk_render_set_mirror_cube_face_etc1`). Draw: `render/c3d/06_draw.inc` `prepareMirror`, shaders
  `mdk_3ds/shaders/mdk_mirror.v.pica` / `.g.pica`.
- The staged ETC1 files exist in the build that made the CIA. Earlier logs show
  `mirror: 5 of 5 cubes ..., 5 baked 512x512 ETC1, 0 built 128x128`, and so does the
  `06e30b56` crash session. So the fallback is probably **not** what the owner sees.
- `MIRRORS` off in the pause menu draws flat white panels (intended).

### Possible causes

1. The mirror faces are encoded **without de-dithering**. The source art is an 8-bit palette image
   with error-diffused gradients. The sky slices are de-dithered before ETC1 (gaussian, sigma 1.0,
   wrapped; `arena_etc1_convert.py` about line 243, `SKY_SIGMA`, `gauss_wrap`), with a comment that
   the dither "is what showed on the 3DS, and ETC1 alone keeps it (worse...)". `encode_mirror_face`
   has no such step. Likely fix: de-dither the **panorama** (not each face, so cube edges still meet)
   before the faces are cut, and bump `MIRROR_SETTINGS` / the baked version so caches rebuild.
2. Sampling is nearest with no mips (`prepareMirror` sets `GPU_NEAREST`, as upstream's point-sampled
   mirror). With 512 faces the dither is crisp. Compare linear filtering when the FILTERING toggle is
   on, and compare how the sky is filtered.
3. The comparison may be against the sky above the mirror, which is de-dithered, so they no longer
   match. Take the same view on the console before changing anything.

### Acceptance

Frame readbacks before/after in LEVEL6 OLYM_7 (`AT=-2200,2440,-2900,0`, mirrors on), cube edges
seamless, the memory and load-time cost unchanged (measured: 3.75 MiB of linear for the 5 cubes,
about 440 ms to read them), `tests/scripts/mirror_cube_tests.cpp` still passing.

---

## 3. LEVEL6: black triangles on the central pyramid

- [x] Investigate. **Done 2026-11-29 (`docs/WORK_LEDGER.md`; evidence
  `.git/mdk-review/todo-level6-2026-11-29/pyramid/`). Cause 2: the level data puts them there.**
  Every pyramid mirror is PEN 1005 (row shift -40, which has a cube). Each face is a three-deep
  stack: a big black base (colour 16 = pure black, layer 0), the mirror tiles (layer 1), then
  smaller black stripes (layer 2) over the mirrors, because the layer rule puts a smaller
  overlapping triangle above a bigger one. Black over mirror: +X face triangles 602, 604, 606, 608,
  605, 607, 581, 584 (layer 2) over mirrors 609-613, 587, 590 (~5,800 sq units); +Y face 569, 573,
  575, 572, 574, 548 (layer 2) and 571 (layer 1) over 576-580, 551 (~4,400); -X and -Y only thin edge
  strips. Cap 3 (upstream's) and cap 15 give the same picture except three slivers (544, 582, 585:
  layer 4 -> 3, ~85 sq units): **not D9.** Every mirror triangle is drawn: **not cause 3.** The
  console frame at the TODO's viewpoint shows the same black as Linux.
  - [ ] **Owner's choice:** (A) keep it -- it is upstream's picture and the data as read; (B) check
    in Ghidra the order MDKD3D.EXE paints a BSP node's triangles: the black ones come FIRST in the
    file in 287 of OLYM_7's 325 dark-over-mirror pairs, so if the original paints a node in file
    order the mirrors land on top there and the port is wrong (a divergence from upstream, whose
    test `AFloorHalfUnderAMirrorTileIsOverIt` pins the opposite for floor triangle 2); (C) mirror
    over black on mirror planes only (a per-material patch, which the owner has ruled out in
    general). Not changed until the owner picks.

### Facts

- Owner, 2026-11-28: on one side of the pyramid in the centre of the mirror room (OLYM_7), on its far
  left, there are black triangles instead of mirrors.
- OLYM_7 mixes mirror triangles (colours 990-1010) and dark triangles on the same planes. Upstream's
  test `tests/game/LayerTests.cpp` "AFloorHalfUnderAMirrorTileIsOverIt" (our
  `tests/scripts/layer_tests.cpp`, about line 285) says dark floor triangle 2 lies **over** mirror
  tile 56: some dark-over-mirror is intended.
- Depth layers: `mdk_core/src/render/arena_scene.cpp` (about line 329), cap `kArenaHighestLayer = 15`
  in `arena_scene.h` (raised from upstream's 3 on 2026-11-27, commit `02ab42bc`, divergence D9). The
  OLYM_7 pyramid corners had 118 square units that needed a 4th layer.
- Z-fighting in this room is fixed and confirmed by the owner (`e045639f`).
- Earlier evidence: `.git/mdk-review/coplanar-fight-2026-11-28/`
  (`hw/hw_olym7_corner_before_after.png`: a dark sliver now sits cleanly on the mirror at the pyramid
  corner), `.git/mdk-review/owner-mirror-flicker-video-2026-11-27/`.

### Possible causes

1. D9: at the old cap the tie resolved to the mirror; now the dark triangle gets its own higher layer
   and always wins. Check by building with the cap at 3 and comparing the same view. The owner may
   prefer the old picture even though it fought.
2. The dark triangles are authored over the mirrors and upstream shows the same: compare upstream's
   C++ and our Linux build from the same camera.
3. A mirror triangle there is not drawn (a non-triangle primitive, a missing cube slot, culling): the
   log prints `mirror: no cube for row shift ...` when a draw is dropped to the fallback.

### Acceptance

Name the triangles (indices, materials, layers) that draw black, show the same view from upstream or
Linux, and put the choice to the owner if the level data itself says black.

---

## 4. Z-fighting as a class of bugs

- [x] Done for arena geometry: coplanar surfaces share one rule in one place (the depth layer and its
  depth pull: `render/depth_pull.h`, `arena_scene.cpp`, 3DS `render/c3d/06_draw_submit.inc` about
  line 257, `pica_matrix`). The cap no longer lets two tie (`02ab42bc`), the pull is a constant depth
  offset so shared edges stay shared (`e045639f`; the decal fix it builds on is `ad997c4f`), and every
  3DS arena draw path was audited as applying it. Tests: `tests/scripts/pica_matrix_tests.cpp`
  (`testTheDepthPullIsADepthOffset`), `tests/scripts/layer_tests.cpp`.
- [x] Explore the rest. **Done 2026-11-29 (branch `fix/todo-level6`, `docs/WORK_LEDGER.md`):** every
  non-layer coplanar draw audited on both backends; the rule is written once in
  `mdk_core/src/render/depth_pull.h` with its standing exceptions (board pull, D8 feet rows, the 3DS
  glow halo nudge, the sun map's acne guards). One fix: the Linux enhanced look cast and received
  the sun shadow from the pulled position (upstream uses the world): both now unpulled. Open, not
  measured: script objects flush with arena faces (needs a census first), end-of-level torn pieces
  losing their layer for a few ticks. The original item, for reference:
  explore the rest: coplanar draws that do **not** use depth layers (effect halos and scorches,
  shadows on floors, the snowboard pull `KurtSprite::boardPull`, Kurt's feet pull in
  `game/kurt_sprite.cpp`, script-placed objects lying on surfaces, the sky-shadow and glow passes).
  For each: route it through the same rule, or record why it differs. Write the rule down once.
  Prove any 3DS change with consecutive frame readbacks while the camera moves (a single frame can
  look clean).

## 5. LEVEL3: the fall before the level does not load (seen 2026-11-29)

- [ ] Investigate.

The owner's New 3DS log (CIA of `1bcbb80d`, `.git/mdk-review/mirror-room-2026-11-29/owner-run-2/
mdk.log` line ~2671), right after LEVEL6's statistics and a save:

```
flow: the fall of level 3 did not load (the renderer refused the fall's ground or meshes)
```

LEVEL3 itself then loaded and ran (`mem[arena HMO_1]`), so the flow skipped the fall sequence
rather than failing. Not looked at: whether it is new (the log of an earlier fall into LEVEL3 on
this console would say), which resource the renderer refused (the fall's ground texture, its
meshes, or memory left after LEVEL6's teardown: the main heap read 21.2 MB used at LEVEL3's start
with the arena allocator still at 31.3 MB), and whether a fall loaded from the menu works.

**Acceptance:** the refused resource named in the log; the fall plays after LEVEL6 on the owner's
console, or the reason it cannot is recorded.

---

## Fixed

- [x] Mirror room z-fighting and flicker: confirmed fixed by the owner, 2026-11-28 (`e045639f`).
