# Run/walk HUD icons

Owner-supplied art (2026-11-29): `kurt_icons_source.jpg` is the combined
source — Kurt walking (top half) and Kurt running (bottom half) on white.

`kurt_walk.png` / `kurt_run.png` are the shipped icons: 256x256
transparent PNGs built by `tools/make_run_icons.py` (white -> alpha by
darkness, colour un-blended from white so edges carry no halo). The HUD
draws one of them in the lower left, chosen by Kurt's effective run
state. Regenerate with:

    python3 tools/make_run_icons.py

On the 3DS the PNGs are converted to ETC1A4 `.t3x` at build time
(`mdk_3ds/tools/run_icons_convert.py`, run by `stage_romfs.sh` into
RomFS `icons/`); the Vulkan build decodes the PNGs directly. Same 256x256
image both ways.
