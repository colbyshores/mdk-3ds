#!/usr/bin/env python3
"""Build the run/walk HUD icons from the owner's combined source art.

Input : assets/run_icons/kurt_icons_source.jpg (one white-background image:
        Kurt walking in the top half, Kurt running in the bottom half)
Output: assets/run_icons/kurt_walk.png, assets/run_icons/kurt_run.png --
        each a 256x256 transparent PNG with the figure centred.

The white background becomes alpha by darkness (255 - min(r,g,b)), and
the colour is un-blended from white so anti-aliased edges carry no white
halo:  out = (in - (1-a)*255) / a  per channel, clamped.
Regenerate: python3 tools/make_run_icons.py
"""
from PIL import Image
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "assets/run_icons/kurt_icons_source.jpg")
SIZE = 256          # the icon texture is square; the draw scales it
FIT = 236           # the figure's longest side inside the square


def white_to_alpha(img):
    px = img.load()
    w, h = img.size
    out = Image.new("RGBA", (w, h))
    op = out.load()
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y][:3]
            a = 255 - min(r, g, b)          # white -> 0, Kurt's dark suit -> high
            if a <= 4:
                op[x, y] = (0, 0, 0, 0)
                continue
            af = a / 255.0
            cr = max(0, min(255, int((r - (1 - af) * 255) / af + 0.5)))
            cg = max(0, min(255, int((g - (1 - af) * 255) / af + 0.5)))
            cb = max(0, min(255, int((b - (1 - af) * 255) / af + 0.5)))
            op[x, y] = (cr, cg, cb, a)
    return out


def figure(img_rgba):
    bbox = img_rgba.getchannel("A").getbbox()
    fig = img_rgba.crop(bbox)
    scale = FIT / max(fig.size)
    fig = fig.resize((round(fig.size[0] * scale), round(fig.size[1] * scale)),
                     Image.LANCZOS)
    canvas = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    canvas.alpha_composite(fig, ((SIZE - fig.size[0]) // 2, (SIZE - fig.size[1]) // 2))
    return canvas


def split_row(img):
    """The empty band between the two figures: the widest all-white run
    of rows in the middle third."""
    w, h = img.size
    px = img.load()
    def white_row(y):
        return all(min(px[x, y][:3]) > 250 for x in range(0, w, 7))
    best_start = best_len = run_start = run_len = 0
    for y in range(h // 3, 2 * h // 3):
        if white_row(y):
            if run_len == 0:
                run_start = y
            run_len += 1
            if run_len > best_len:
                best_len, best_start = run_len, run_start
        else:
            run_len = 0
    return best_start + best_len // 2


def main():
    src = Image.open(SRC).convert("RGB")
    mid = split_row(src)
    halves = {"kurt_walk": src.crop((0, 0, src.size[0], mid)),
              "kurt_run": src.crop((0, mid, src.size[0], src.size[1]))}
    for name, half in halves.items():
        icon = figure(white_to_alpha(half))
        dst = os.path.join(ROOT, "assets/run_icons", name + ".png")
        icon.save(dst)
        alpha = icon.getchannel("A")
        print("%s: %dx%d, alpha bbox %s, corners %d/%d/%d/%d" %
              (dst, SIZE, SIZE, alpha.getbbox(),
               alpha.getpixel((0, 0)), alpha.getpixel((255, 0)),
               alpha.getpixel((0, 255)), alpha.getpixel((255, 255))))


if __name__ == "__main__":
    main()
