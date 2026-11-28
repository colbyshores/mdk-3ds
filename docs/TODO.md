# TODO

Open items noted by the owner and not yet being worked. Causes below are guesses until checked.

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

## Fixed

- [x] Mirror room z-fighting and flicker: confirmed fixed by the owner, 2026-11-28 (the depth pull as
  a constant depth offset, `e045639f`).
