# 1.0.8 plan: frame-time work on the Old 3DS, and the level loop's redesign

Written 2026-12-02, while 1.0.7 (the heap-pin release) was in its last appliance run.
This file is the resume point: everything needed to pick 1.0.8 up cold is here or
linked from here. Update the checkboxes and the "Status" lines as work lands.

## Goal

Make the busiest scenes run faster on the original 3DS **without changing the picture**,
and make the level's frame loop (`mdk_3ds/src/level_3ds.cpp`, one ~3,100-line function)
readable at a glance. Ship as 1.0.8 through the usual flow: the owner's 3DS first
(over FTP, numbered as the current production version), production only after the
owner's go.

## Ground rules (read before touching anything)

- **`AGENTS.md`** is the contract. R1-R11, T1/T2, C-with-classes (§10), P1-P10. In
  particular, gameplay-gated math is NOT touched: `mdk::multiply`, `rotation_of`,
  their libm trig, and anything pinned `@vfp-exempt`. Settled: the trig LUT, the mip
  cap, HD through the bubble.
- **No complexity without a measured gain** (owner). A candidate is kept only if the
  appliance A/B says it wins; otherwise its branch is dropped. Plain, readable code.
- **Experiments live on throwaway branches** (owner). Each candidate has its own
  branch (below). The winners merge to `main`; the rest are deleted.
- **The appliance is shared** with the owner's other project. Measure many variants
  per push (see "The A/B harness"), never one push per variant.
- **Testing agents run Sonnet at medium effort**; the operator never touches the
  console (AGENTS.md P10 trap 8).
- **Low priority** on every build and test: `nice -n19 ionice -c2 -n7`.
- **Full host suite before every commit**: `make -C tests/scripts test`, plus
  `tools/check.sh`; `tests/scripts/arm_compile_check.sh` when a pinned 3DS file moves.
- **Every piece of work gets a `docs/WORK_LEDGER.md` entry** (what, why, evidence, commit).

## Where the candidates came from

`docs/3DS_PERF_CANDIDATES_2026-12-02.md`: a read-only review (Fable) of the frame, with
a ranked table, the top five worked out, and a "considered and rejected" list. **None
of its numbers are measured.** They come from a pacing model fitted to the 11-27
appliance logs (`.git/mdk-review/final-pass-2026-11-27/combat-L8.log`), and the `obj`
figure predates the object-stream commits.

The model, in one line: the loop runs sim -> `C3D_FrameBegin` -> build draws ->
`C3D_FrameEnd`, and SYNCDRAW waits a frame tick before waiting on the GPU. So the
period is about `d + max(g, s)` (d = CPU work between Begin and End, g = GPU time,
s = sim before Begin), plus a vblank wait when the CPU is early. CPU work inside
Begin/End adds to the frame 1:1; sim work is hidden behind the GPU until it exceeds it.

Baselines to beat (11-27, Old 3DS, stereo, 90 s steady):

| Scene | Mean period |
|---|---|
| L8 GUNT_2 combat | 41.79 ms (2/3-vblank alternation) |
| L8 route | 24.44 ms |
| L7 bomber | 26.37 ms |

**Re-take these first**: the frame has changed since 11-27.

## Branches (queued off `main`; rebase onto the final 1.0.7 `main` before starting)

| Branch | What | Candidate # | Order |
|---|---|---|---|
| `perf/108-ab-harness` | In-run A/B switching plus the `end_frame` sub-span timers | 6 (+ the A/B design) | 1st: prerequisite |
| `perf/108-prebuild-draws` | Build objects and effects before `C3D_FrameBegin` | 1 (and later 15) | 2nd |
| `perf/108-cull-before-transform` | Conservative sphere cull before the blended transform | 3 | 3rd |
| `perf/108-spark-one-draw` | One palette texture and one draw for all sparks | 5 | 4th |
| `perf/108-late-frame-nosync` | Skip the SYNCDRAW tick wait when the frame is already late | 2 | Owner's call on pacing |
| `perf/108-pose-part-boxes` | Per-part pose boxes cached beside each pose | 4 | Only after #1, and only if callgrind says so |
| `refactor/108-level-loop` | Group `runLevel3ds`'s ~117 shared objects into cohesive structs | redesign | After the perf winners merge |

Candidates 7-14 (halo colour cache, rest-pose meshes, arena index, `partBounds`
scratch, E11 re-measure, pose blend, shadow-lit transitions, sprite frame in UVs) stay
in the backlog below. Give one a branch only if the sub-span timers point at it.

## The A/B harness (`perf/108-ab-harness`): one push, many variants

A 298 MB `.3dsx` takes about 20 minutes to push to the appliance. One run per variant
would be hours of appliance time. So:

1. **Every candidate is behind a runtime switch**, not a build flag. A plain
   `bool` in the renderer or the frame loop, default to today's behaviour. Harness
   builds only.
2. **The harness alternates windows.** In one run at a fixed scene: baseline, A,
   baseline, B, baseline, A+B, and so on, each window N seconds after a settle period.
   Each window logs its own `profile:` line: mean, p95, the vblank histogram, the
   sub-spans, and `C3D_GetDrawingTime` GPU ms. Alternating cancels drift (heat,
   streaming state).
3. **The sub-span timers** go inside `mdk_render_end_frame` (`render/c3d/03_frame.inc`
   ~261-344): prepare, shadows, each eye, and `C3D_FrameEnd`. Today 8-9 ms there is
   unattributed (199 submits, ~16k command words per frame on 11-27).
4. **The scene:** the final-pass combat recipe,
   `LEVEL=8 AT=-200,53,-7,0 ARENA=GUNT_2 GOD=1 AUTOAIM WIN=1 PROFILE=1 HDROMFS=1`,
   stereo on, cap off. Add one light scene (the L4 walk) for no-regression.
5. **The picture:** a left-eye readback (`--capture`) per variant at the same frame,
   diffed against the baseline. It must be 0 for every candidate except #2, which
   changes pacing, not pixels.

Harness code lives on the harness branch line (`throwaway/chain-v2` carries PROFILE,
WIN, AT, ARENA, AUTOAIM, TOGGLES and CHAIN today). A measurement build merges the
candidate branches onto it. The switches themselves are small enough to ship on
`main` if a winner needs one at runtime. Otherwise the winner merges with its switch
removed.

**Acceptance per candidate:** steady mean AND p95 better than the interleaved
baseline by more than the run-to-run spread (measure the spread from the baseline
windows themselves), a pixel diff of 0, and no regression in the light scene. Then
the full host suite, an independent review, the ledger entry, and the merge.

## TODO

### 0. Before starting
- [x] 1.0.7 is in production (owner's go), so `main` is final for 1.0.7. (Published 2026-12-03, WORK_LEDGER.)
- [x] Winners re-applied on final `main` (`perf/108-prebuild-draws`); throwaway candidates were branched off `throwaway/chain-v2` at the owner's direction instead of the perf branches.
- [x] Appliance used serially through the campaign (owner-directed session).

### 1. `perf/108-ab-harness`
- [ ] Sub-span timers inside `mdk_render_end_frame` (prepare / shadows / eye L / eye R / FrameEnd).
- [ ] The runtime-switch table (one `bool` per candidate, default off) and the window
      scheduler in the harness (baseline interleaved).
- [ ] Per-window `profile:` lines, including GPU ms from `C3D_GetDrawingTime`.
- [ ] Self-test: a build with no candidates still runs every window and logs every line.
- [x] Baselines re-taken (35.99 ms steady, spread 0.011 mean / 0.3 p95); C6 sub-spans measured (`hwendsub`), eyes+book dominates the end span; backlog stayed unbuilt.

### 2. `perf/108-prebuild-draws` (candidate 1)
- [ ] Move the object loop (`level_3ds.cpp` ~2476-2519) and `effectsView.build`
      (~2657) after the final camera (~1857) and before `mdk_render_begin_frame` (~2338).
- [ ] Split the layered-back decision out of `arenaViews.draw` (~2414,
      `arena_views.cpp` 536-585) as a const query, so `objectStream.back` can read it first.
- [ ] Leave `objectDraw.draw` / `effectsDraw.draw` where they are: the upload to
      linear memory stays after the GPU fence (P3).
- [ ] Nothing before Begin writes linear memory or calls `mdk_render_*`. Check it.
- [x] C1: steady 33.755 / p95 34.9 vs 35.99 / 42.0; 3-vblank 127 -> 49; L4 FIXED capture diff 0 (byte-identical). MERGED to main (1f323b78).

### 3. `perf/108-cull-before-transform` (candidate 3)
- [ ] Conservative sphere from `frameBlend.positionOf(obj)`, radius = (|local centre|
      + half diagonal + `partSweep`) x |scale| + lift + stereo margin.
- [ ] Exclude swapped models and `FlagRolling` objects (skewed basis).
- [ ] Survivors take today's exact path (`frameBlend.transformOf`). Do not touch
      `mdk::multiply` / `rotation_of`.
- [x] Measured and REJECTED: 36.369 / p95 42.3 vs baseline -- worse than spread. Corner/draw counts unchanged was not enough.

### 4. `perf/108-spark-one-draw` (candidate 5)
- [ ] First count the spark share of effect draws on the host (`tick1 dump effects`).
      Build only if it is real.
- [ ] A 16x16 palette texture per palette; each spark's corners take its colour's texel centre.
- [x] Measured and REJECTED: combat steady 35.875 / p95 41.9 -- inside spread, despite a real 34-colour spark share at storm peak on the host probe.

### 5. `perf/108-late-frame-nosync` (candidate 2): owner's call
- [ ] Pass `0` instead of `C3D_FRAME_SYNCDRAW` when a tick period has already elapsed
      since the last Begin (`03_frame.inc:66`).
- [x] Numbers win (34.959 / p95 37.6, skips 2568/2570) but HELD: staged on `perf/108-late-frame-nosync` (ca1cc01a) for the owner's panel tearing verdict; not merged.
- [ ] The owner looks at the panel for tearing and judges the pacing. P3 says keep
      citro3d's sync unless measured, so this needs both the numbers and the owner's eye.

### 6. `perf/108-pose-part-boxes` (candidate 4): conditional
- [x] Callgrind: poseBounds 6.44% of tick1 -- built, goldens unmoved, but REJECTED: alone 35.743/39.4 and combined with C1 33.609/34.6 vs C1's 33.755/34.9, inside spread.
- [ ] Per-part min/max beside each cached pose (`pose_cache.cpp` ~220-237), combined
      in the same order: bit-identical. `tick1` and `vm_tests` goldens must not move.

### 7. `refactor/108-level-loop` (the redesign)
- [ ] Group the ~117 objects `runLevel3ds` shares between its load and its frame loop
      into a handful of cohesive structs (the level's world and views; Kurt and the
      camera; the scripts runtime; the HUD and menus; audio). Then split the load, the
      frame loop and the teardown into their own functions/files, each taking only
      the groups it needs.
- [ ] Not a wall of `auto& x = s.x;` references. If it reads worse than today, stop.
- [ ] Measure: the frame time must not move (A/B harness, baseline vs refactor).
- [ ] Update the source-pinning tests that read `level_3ds.cpp`
      (`main_3ds_flow_test.sh`, `run_end_test.sh`, `frontend_frame_blend_test.sh`,
      `frontend_solid_pin_test.sh`, `arm_compile_check.sh`, `hotpath_corpus.json`).
- [ ] Done after the perf winners merge, so their diffs don't conflict with the move.

### 8. Release
- [ ] Bump `mdk_3ds/cia/VERSION` and `updater_host_local_version` together.
- [ ] Owner-test CIA numbered as the current production version, FTP to the owner's
      3DS (`ftpd-pro`, port 5000; DHCP moves the address, so ask). Production only on
      the owner's go.

## Backlog (no branch yet)

From `docs/3DS_PERF_CANDIDATES_2026-12-02.md` ideas 7-15. Promote one only when the
sub-span timers point at it:
- 7: halo colour per sprite entry (three `powf` per glowing sprite per frame);
- 8: persistent meshes for rest-pose objects (bounded; L8 has ~3 MB linear free);
- 9: arena index instead of string compares and map lookups;
- 10: `partBounds()` into a scratch vector (chain gun / sniper);
- 11: re-measure E11 by GPU ms;
- 12: pose blend in one pass, or off for far objects (slight look change);
- 13: count shadow-lit <-> plain transitions per eye;
- 14: sprite frame in quad UVs;
- 15: Kurt's cover search and the HUD build before Begin (extends #1).

## Known, not planned for 1.0.8

- **libctru's linear/VRAM free-list nodes.** `MemPool::Deallocate` mallocs a 16-byte
  node in the main heap for every non-adjacent linear or VRAM free. Where one lands
  mid-level, it splits the main heap for as long as that free-list fragment lives
  (cycle 10 of the 1.0.7 chain, 2026-12-02: one at +14 MB halved a 16.8 MB free
  region). It is inherent to libctru. 1.0.7's answer is to remove the load's largest
  contiguous requests (Kurt's sprite archive is read once per session), not to chase
  the nodes.
- **`arm_compile_check.sh` in `make test`.** It needs devkitARM and the generated
  shader header, so it stays a separate gate.
