# TODO

Open items noted by the owner and not yet being worked. Causes below are guesses until checked.

## Crash: out of memory in LEVEL6 (highest priority)

- [ ] **The CIA runs out of main memory in LEVEL6** (owner, 2026-11-28, build `06e30b56`; second
  crash). Log: `.git/mdk-review/crash2-2026-11-28/mdk.log`: `mem[OOM]` after resuming from the pause
  menu in OLYM_8, used 31.4 MB of the 33.4 MB main heap.
  - The heap climbs with each newly entered area and is not given back: loop start 20.6 MB,
    COLYM_1 22.7, OLYM_3 24.7, COLYM_3 26.0, COLYM_4 26.9, OLYM_6 27.6, OLYM_7 28.5, COLYM_7 30.5,
    OLYM_8 30.3, then OOM at 31.4.
  - So the removed-object leak (fixed, `8968b7ba`) was only part of it. The earlier tour that showed
    revisits staying flat does not cover this: first visits accumulate across the level.
  - Possible cause: per-area data kept after Kurt leaves (the scripts' objects of visited areas,
    object models and animation caches, parsed area data, collision). Not traced; account for what
    each area allocates and release it when the area leaves the window.
  - The CIA runs in the 64 MB mode, as the Old 3DS does; the `.3dsx` on a New 3DS has a 96 MiB
    main heap and hides this. A bigger memory mode would not fix the Old 3DS.

## LEVEL6 mirror room

- [ ] **Mirrors look like 8-bit indexed colour instead of the ETC1 versions** (a regression; owner, 2026-11-28).
  - Possible cause 1: the 512x512 ETC1 cubes are rejected at load (missing or stale stamp) and the
    game falls back to the 128x128 cubes it builds from the paletted panorama. The log's `mirror:`
    line says how many were `baked` and how many `built`; an earlier CIA run showed 5 of 5 baked, so
    check the log from the build that shows it.
  - Possible cause 2: the baked cubes load, but the baker copies the panorama's palette colours
    without the de-dithering the ETC1 sky slices get, so the 8-bit dither shows
    (`mdk_3ds/tools/arena_etc1/arena_tex_export.cpp`).

- [ ] **Black triangles instead of mirrors on the far left of one side of the central pyramid**
  (owner, 2026-11-28).
  - Possible cause 1: dark triangles on the same plane now draw over the mirror tiles. The layer cap
    change (3 to 15, divergence D9) changed which of the overlapping surfaces there wins.
  - Possible cause 2: it is how the level is built (a dark half lies over a mirror tile by design),
    and upstream shows the same. Compare the same view on Linux and upstream first.

## Z-fighting as a class of bugs

- [x] Mostly done: coplanar arena surfaces share one rule in one place (the depth layer and its
  depth pull); the layer cap no longer lets two surfaces tie (`02ab42bc`, D9), the pull no longer
  moves shared edges (`e045639f`), and every 3DS draw path was checked to apply it.
- [ ] Explore the rest: audit the coplanar draws that do not use depth layers (effect halos and
  scorches, shadows on floors, the snowboard and Kurt's feet offsets, anything script-placed on a
  surface) and route them through the same rule or record why not; write the rule down once.

## Fixed

- [x] Mirror room z-fighting and flicker: confirmed fixed by the owner, 2026-11-28 (the depth pull as
  a constant depth offset, `e045639f`).
