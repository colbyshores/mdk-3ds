#!/usr/bin/env python3
"""Convert the run/walk HUD icons (assets/run_icons/*.png, 256x256 RGBA)
to ETC1A4 .t3x for the RomFS.

    python3 mdk_3ds/tools/run_icons_convert.py <out-dir>

No mip chain (the Kurt converter's rule: an icon is drawn at a fixed
size, so level 0 alone is sampled). The image is fed to tex3ds top row
first, the orientation the backend's compressed-texture rectangle
assumes (kurt_etc1_convert.py). ETC1A4's 4-bit alpha keeps Kurt's
colour key exact: source alpha 0/255 become 0/15.
"""
import os
import subprocess
import sys

TEX3DS = os.environ.get("TEX3DS", "/opt/devkitpro/tools/bin/tex3ds")
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
ICONS = ["kurt_walk", "kurt_run"]


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: run_icons_convert.py <out-dir>")
    out_dir = sys.argv[1]
    os.makedirs(out_dir, exist_ok=True)
    for name in ICONS:
        src = os.path.join(ROOT, "assets/run_icons", name + ".png")
        dst = os.path.join(out_dir, name + ".t3x")
        r = subprocess.run([TEX3DS, "-f", "etc1a4", "-q", "high", src, "-o", dst],
                           capture_output=True, text=True)
        if r.returncode != 0 or not os.path.exists(dst):
            sys.exit("run_icons_convert: tex3ds failed for %s: %s"
                     % (src, (r.stderr or r.stdout).strip()[:200]))
        print("run_icons_convert: %s -> %s (%d bytes)" % (name, dst, os.path.getsize(dst)))


if __name__ == "__main__":
    main()
