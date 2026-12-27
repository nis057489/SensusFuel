#!/usr/bin/env python3
"""Makes the app's pictures (needs Pillow). The results are in the repository, so this is only needed to change them.

The unit scales the whole canvas, so what is drawn in assets/ takes up only 68 % of it, as in Homebrew and Weather: SIZES."""
import os

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIZES = {"app_pane": (84, 56), "icon": (84, 56), "mini": (80, 54), "tile_icon": (176, 120)}      # canvas, drawing


def pump(n, colour=(255, 255, 255, 255)):
    im = Image.new("RGBA", (n * 4, n * 4))
    d, u = ImageDraw.Draw(im), n * 4 / 24
    box = lambda a, b, c, e, r, f: d.rounded_rectangle((a * u, b * u, c * u, e * u), r * u, fill=f)
    box(5, 3, 14, 20, 1.4, colour); box(3.6, 19, 15.4, 21, .6, colour); box(7, 5.2, 12, 10, .5, (0, 0, 0, 0))
    d.line([(14 * u, 12.5 * u), (16.4 * u, 12.5 * u), (16.4 * u, 17 * u), (19.6 * u, 17 * u), (19.6 * u, 8 * u), (16.8 * u, 5 * u)], fill=colour, width=int(1.5 * u), joint="curve")
    return im.resize((n, n), Image.LANCZOS)


def app_icon(canvas, size):
    s = size * 4
    im = Image.new("RGBA", (s, s))
    for y in range(s):
        k = y / s
        ImageDraw.Draw(im).line((0, y, s, y), fill=tuple(int(a + (b - a) * k) for a, b in zip((44, 170, 98), (18, 96, 74))) + (255,))
    p = pump(int(s * .74)); im.alpha_composite(p, (int(s * .13), int(s * .13)))
    m = Image.new("L", (s, s)); ImageDraw.Draw(m).rounded_rectangle((0, 0, s - 1, s - 1), s * .22, fill=255); im.putalpha(m)
    out = Image.new("RGBA", (canvas, canvas))
    out.alpha_composite(im.resize((size, size), Image.LANCZOS), ((canvas - size) // 2,) * 2)
    return out


pump(160).save(os.path.join(HERE, "qml", "icons", "pump.png"), optimize=True)
for name, (canvas, size) in SIZES.items():
    app_icon(canvas, size).save(os.path.join(HERE, "assets", name + ".png"), optimize=True)
