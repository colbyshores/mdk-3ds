<!-- Fable 5.2 read-only review, 2026-12-02, commissioned by the owner while 1.0.7 was in test.
     Not measured: every gain is a model or a guess until an appliance A/B says otherwise. -->

# MDK 3DS performance review: ranked candidates for the Old 3DS

Nothing here was measured by me and no device was touched. Estimates come from the 2026-11-27 appliance logs (`.git/mdk-review/final-pass-2026-11-27/combat-L8.log`), the ledger, and disassembly of `libcitro3d.a` and `mdk_3ds/mdk.elf`.

- **Tree read:** the working tree at `d665a6a3` (= `main`), which carries two uncommitted edits (`02_lifecycle.inc`, `06_queue.inc`); line numbers are from that tree.
- **Vault:** read from disk only, not through the MCP servers.
- **Stale baseline:** the 11-27 `obj` figures predate the perf-og object-stream commits, so `obj` is roughly 1–2 ms lower today than the 8.1 ms used below.

## The finding that orders the list

`C3D_FrameBegin(C3D_FRAME_SYNCDRAW)` waits one frame-counter tick first and only then waits for the GPU queue (disassembly: `tst r0,#1` → `gspWaitForAnyEvent` loop → `gxCmdQueueWait`). The frame loop runs sim → Begin → build draws → End. So the period is about `d + max(g, s)`, plus the vblank wait when the CPU arrives early:

- `d` is the CPU work between Begin and End.
- `g` is the GPU time.
- `s` is the sim before Begin.

This reproduces the L8 GUNT_2 combat window 12 (`d` ≈ 19.9, `s` ≈ 10.5, `g` ≈ 17.95 ms):

| | Model | Measured |
|---|---|---|
| Frame period | alternates 37.85 / 45.5, mean 41.7 ms | 41.79 ms |
| `begin` span | 11.25 ms | 11.33 ms |
| CPU wait on GPU | 7.45 ms | 6.7–7.1 ms |

Two consequences:

- **Work between Begin and End adds to GPU time 1:1.** Today that is objects 6–8 ms, effects 1.5 ms and `end` 8.8 ms.
- **Sim time is hidden behind the GPU.** Scripts and Kurt cost nothing on the period until `s` exceeds `g`.

## Ranked table

| # | Title | Where | Est. gain (basis) | Fidelity | Risk | Effort |
|---|---|---|---|---|---|---|
| 1 | Build objects and effects before `C3D_FrameBegin` | `level_3ds.cpp:2338`, `:2464-2557`, `:2657` | L8 combat 41.7 → ~33.3 ms; −3 to −4 ms on the L8 route and L7 bomber (pacing model) | none | medium | S–M |
| 2 | Skip the SYNCDRAW tick wait when the frame is already late | `03_frame.inc:66` | L8 combat −3.8 ms alone; −1.6 to −1.8 ms on lighter GPU-bound routes (model) | none in pixels; pacing changes | medium | S |
| 3 | Cull objects before computing their blended transform | `level_3ds.cpp:2517`, `object.cpp:200-213`, `matrix.h:47-60` | ~39 µs per culled object; ~3–4 ms in GUNT_2 (object count inferred), ~0.5 ms in a 22-object corridor | none | low | S |
| 4 | Cache per-part pose boxes beside each cached pose | `script_runtime_objects.inc:45`, `:409`; `pose_cache.cpp:220` | 1.5–4 ms of sim per frame in combat (guess); counts only after #1 | none, bit-identical | low–medium (gameplay code) | M |
| 5 | One draw for all sparks | `effects_view.cpp:586-591` | ~1–2 ms in kill bursts, ~0.3 ms steady (spark share unknown) | none intended | low | M |
| 6 | Sub-span timers inside `mdk_render_end_frame` | `03_frame.inc:261-344` | prerequisite: most of `end`'s 8.2–9.3 ms is unattributed | none | none | S |
| 7 | Cache the halo colour per sprite entry | `effects_view.cpp:494-497` | ~0.1–0.4 ms in bursts (guess) | none | low | S |
| 8 | Persistent meshes for rest-pose objects | `object_view.cpp:612-650` | ~1.1 µs per corner not copied; share unknown | none | medium (linear memory) | M |
| 9 | Arena index instead of string compares and map lookups | `level_3ds.cpp:712-727`, `platforms.cpp:101` | 0.1–0.3 ms (guess) | none | low | S |
| 10 | `partBounds()` into a scratch vector | `script_runtime_combat.inc:348`, `:523` | removes heap allocations per shot tick | none | low | S |
| 11 | Re-measure E11 by GPU ms | `docs/3DS_PERF_EXPERIMENTS.md` E11 | unknown; its old verdict used a metric the alternation pins | as E11 | low | S |
| 12 | Pose blend in one pass, or off for far objects | `object_view.cpp:526-541` | ≤0.3 ms (ledger: 3.33 → 3.66 ms on L7) | none / slight | low | S |
| 13 | Count shadow-lit ↔ plain transitions per eye | `06_draw.inc:80-148` | unknown until #6 | none | medium | M |
| 14 | Bake a sprite's frame into its quad UVs | `effects_view.cpp:443-472` | fewer sprite draws in explosions; unknown | none | medium (paged strips) | M |
| 15 | Move the Kurt cover search and HUD build before Begin | `level_3ds.cpp:2707`, `:2777` | up to the ~1.2 ms unattributed span | none | low | S–M |

## Top 5 worked out

### 1. Build objects and effects before `C3D_FrameBegin`

- **Now:** `mdk_render_begin_frame` is at `level_3ds.cpp:2338`. The object loop (`:2476-2519`, `objectView.addObject`) and `effectsView.build` (`:2657`) run after it. Both only fill CPU-side vectors; `object_view.cpp` and `effects_view.cpp` make no `mdk_render_*` calls.
- **Change:** run the object loop and `effectsView.build` after the camera is final (`:1857`) and before Begin. Leave `objectDraw.draw` (`:2557`) and `effectsDraw.draw` (`:2658`) where they are, so the upload to linear memory still happens after the GPU fence.
- **One dependency:** `objectStream.back` reads `layeredBack`, which `arenaViews.draw` returns (`:2414`, `arena_views.cpp:536-585`). Split out the layered decision as a const query so it can run first.
- **Why faster here:** the 6–9 ms moves into the window where the GPU is still drawing the previous frame. `../tsunami-2010` did the same split (vault `10-projects/tsunami-2010/findings/c3d-frame-pipelining-syncdraw-overlap.md`).
- **Gain:**
  - L8 combat: `s` becomes ~19.9 and `d` ~10.5, so the period is 30.4 ms and the frame locks at 2 vblanks (41.7 → 33.3 ms, 24 → 30 fps). The margin is 2.9 ms, so kill bursts will still spill.
  - L8 route: floor 22.6 → ~19 ms.
- **Fidelity:** none; same data, same order.
- **Risks:** nothing before Begin may write linear memory or call the renderer (P3). A first-use `layoutOf` build now lands before Begin, which is harmless.
- **Measure:** the final-pass combat recipe (`LEVEL=8 AT=-200,53,-7,0 ARENA=GUNT_2 GOD=1 AUTOAIM WIN=1 PROFILE=1 HDROMFS=1`, stereo on, cap off), two runs each side. Compare:
  - steady mean and p95;
  - the vblank histogram (was 2:2444 3:704);
  - the `wait` span, which should fall toward 0;
  - one light scene (L4 walk) for no regression, and a frame readback diff of 0.

### 2. Skip the SYNCDRAW tick wait when the frame is already late

- **Now:** `03_frame.inc:66` always passes `C3D_FRAME_SYNCDRAW`. A frame whose CPU side finishes before the GPU waits for the next tick even though it is already over a vblank old.
- **Change:** keep the tick of the last Begin return. Pass `0` instead of `C3D_FRAME_SYNCDRAW` when one tick period (16.7 ms, or 33.3 ms with `cap30Fps`) has already elapsed.
- **Why faster:** the period becomes exactly `d + max(g, s)` instead of rounding up on alternate frames.
- **Gain (model):**

  | Scene | Now | With the skip |
  |---|---|---|
  | L8 combat | 41.7 ms | 37.85 ms |
  | L8 route | 24.44 ms | ~22.6 ms |
  | L7 bomber | 26.37 ms | ~24.8 ms |
  | L8 combat, `cap30Fps` on (never run) | 37.85 / 62 alternating, about 20 fps | 37.85 ms |

- **Fidelity:** pixels unchanged; frame pacing is less regular, which is the owner's call.
- **Risks:**
  - P3 asks that citro3d's sync be kept unless an alternative is measured, so this needs the A/B.
  - This citro3d swaps buffers in `onQueueFinish`, not at vblank. Check for tearing by eye on the panel.
- **Measure:** same scene with `cap30Fps` off and on; add a counter of skipped syncs; compare mean, p95 and the histogram.

### 3. Cull objects before computing their blended transform

- **Now:** `level_3ds.cpp:2517` evaluates `frameBlend.transformOf(obj)` for every visible object, then `addObject` culls it (`object_view.cpp:497-498`). The transform (`object.cpp:200-213`) is four `mdk::multiply` calls plus six libm trig calls. Each multiply makes 48 `fmaf` calls (`matrix.h:47-60`), and on this target `fmaf` is three `vcvt`, a `vmla.f64` and a `vcvt` behind a `bl`. That is 192 `fmaf` calls per object, per frame.
- **Change:** before the transform, test a conservative sphere:
  - centre: `frameBlend.positionOf(obj)`;
  - radius: (|local centre| + half diagonal + `partSweep`) × |scale|, plus lift and the stereo margin.

  Skip the object if the sphere is outside. Survivors take today's exact path. Exclude swapped models and `FlagRolling` objects, whose basis can be skewed.
- **Why faster:** culled objects pay a lerp and six plane tests instead of ~8,000 cycles.
- **Gain:** the 2026-11-23 corridor data (`docs/HANDOFF_MUSE.md`) fits ~1.1 µs per corner plus ~39 µs per object. GUNT_2's 7.6 ms for 2,139 corners then implies 100–135 objects, most of them culled, so about 3–4 ms. The object count is my inference, not a logged number.
- **Fidelity:** none; the conservative sphere contains the exact one.
- **Do not touch:** `mdk::multiply`, `rotation_of` or their libm trig. They are gameplay-gated and pinned (`object.cpp:73-77`).
- **Measure:** the `obj` span and corner/draw counts in the combat scene (corners and draws must be unchanged), plus a readback diff of 0.

### 4. Cache per-part pose boxes

- **Now:** `poseBounds` (`script_runtime_objects.inc:45-100`) and `partBoundsInto` (`:409-437`) scan every vertex of the pose on every call. Callers loop over all same-arena objects:
  - `solidsWithin` (`platforms.cpp:95-122`), reached from eight `nearby()` sites in Kurt's step;
  - `fireChainGun` (`script_runtime_combat.inc:339-378`);
  - `touchDamage` (`hazards.cpp:80-113`);
  - `clipView` (`platforms.cpp:180`).
- **Change:** store a per-part min/max array beside each cached pose, in `RestPose` and in each baked frame (`pose_cache.cpp:220-237`), computed when the pose is made. `poseBounds` then combines the visible parts' boxes.
- **Why faster:** a few dozen compares replace hundreds of float compares per object per call.
- **Gain:** a guess. Kurt costs ~1.6 ms per step (3.9 ms per frame) in combat and scripts ~6 ms per frame, with no profile of how much is pose scanning. Run the host callgrind route probe the ledger used for `touchDamage` first, and build only if these two functions are a large share.
- **When it pays:** not on today's frame period (sim is hidden). After #1, `s` is the critical path in combat, and in bursts sim reaches 15–16 ms.
- **Fidelity:** bit-identical; the same per-part min/max, combined in the same order.
- **Risk:** this is gameplay code; `tick1` and `vm_tests` goldens must not move.
- **Measure:** `kurt` and `scripts` sub-spans (`WIN=1`) in the combat scene, then p95 and frames over 33.3 ms with #1 in place.

### 5. One draw for all sparks

- **Now:** each spark triangle gets `resolveFlat(colour)` (`effects_view.cpp:586`). `batchFor` (`:363-377`) keys on the colour, so every distinct palette colour is its own batch, its own 1×1 texture and its own draw.
- **Change:** one 16×16 palette texture per palette. A spark's three corners take the texel-centre UV of its colour index. One surface, one batch, one draw.
- **Why faster:** each draw is submitted once per eye.
- **Gain:** in the 11-27 kill burst, effect draws went 17 → 58 and `end` went 8.2 → 10.8 ms, about 63 µs per effect draw across both eyes. The spark share of those draws is unknown. Count it on the host first with `tick1 dump effects`, as the halo batch did. It also removes the 1×1 textures made in play (29 made, 12.2 ms over that run).
- **Fidelity:** none intended; all three corners share a texel centre, so filtering returns the same colour. Verify by capture.
- **Risk:** the flat-surface shading path must stay the same.
- **Measure:** `fx draws` and `end` in burst windows; lowest one-second fps.

## Ideas 6–15

6. **`end` sub-spans.** Time prepare, shadows, each eye and `C3D_FrameEnd` separately. The log shows 199 submits and 16,007 command words per frame, with texture binds deduped only 4% of the time. At the 10.5 µs the halo batch measured per draw, draws explain about 2 ms; the rest is unattributed.
7. **Halo colour.** Three `powf` per glowing sprite per frame depend only on the texture entry; store them when the glow is measured.
8. **Rest-pose meshes.** Doors, pickups and scenery re-stream identical model-space corners every frame. Keep one mesh per layout and queue only the world matrix. This differs from the rejected kept-corner cache, which still copied. L8 has only ~3 MB linear free, so bound it.
9. **Arena index.** `objectLook` is a `std::map<std::string>` lookup per object per frame, and gameplay loops compare `obj->arena` strings. Intern to an index.
10. **`partBounds()` scratch.** It returns a fresh vector per call in the chain gun and sniper paths. Hazards and platforms already use the scratch form.
11. **E11 by GPU ms.** Its A/B used the frame mean, which the 2/3-vblank alternation holds near 41.7 ms. `C3D_GetDrawingTime` did not exist in the harness then.
12. **Pose blend.** It lerps every vertex into `blendPose_` and then copies per corner. Do it in one pass, or pass alpha 1 for distant objects (slight: far animation at 30 Hz).
13. **Shadow-lit transitions.** Each switch reinstalls four texenv stages, several texture binds, seven uniforms and a 4×4. Count them per eye before considering any reorder.
14. **Sprite frame in UVs.** Same-texture sprites with different frames cannot coalesce because the frame is a uniform. Strips over 1024 are paged in the backend, which complicates this.
15. **More of #1.** Kurt's cover search and the HUD vertex build are CPU-only but interleaved with queue calls; split and move them.

## Considered and rejected

- **Spatial batch splitting, occlusion, indexed arena geometry:** arenas are 600–1,300 triangles; the ledger bounds hidden geometry at ≤2 ms GPU.
- **Dropping `C3D_FrameEnd(0)`'s whole-linear-heap flush:** confirmed in disassembly that it flushes all 30 MiB each frame. Removing four per-upload flushes saved only 0.65 ms, so I estimate 0.2–0.4 ms, and P3 says keep it.
- **Inlining or replacing `fmaf` in `mdk::multiply`, or a LUT for `rotation_of` / `rotatedZ`:** gameplay-gated arithmetic with pinned exemptions. #3 avoids the calls instead.
- **Full command-list pipelining with a second command buffer:** it would hide `end` too, but it goes around the `C3D_FrameBegin` fence (P2/P3).
- **Object build or sim on core 1:** core 1 is the streaming worker by the architecture document.
- **Sorting opaque draws by texture:** draw order carries the coplanar and depth-layer rules (D9/D10); no measured basis yet.
- **Already measured and closed in the ledger:** VRAM textures (0.6 ms GPU, not kept), NEAREST shadow sampling, CPU and vertex-shader light, fog-unit haze, the E7 prewarm, 16-bit stores, the kept-corner cache.
- **Owner decisions:** catch-up step cap, tick-rate LOD, closed-form debris, per-model paths, PICA morphing, cores 2 and 3.
- **Settled:** trig LUT, mip-chain cap, HD through the bubble.