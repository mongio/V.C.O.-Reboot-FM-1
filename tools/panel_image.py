#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Turn 240x80 pictures into indexed RGB565 arrays for the FM-1 display (the format of frontpanels.h).
usage: panel_image.py OUT.h name=picture.png [name=picture.png ...]"""
import sys
from PIL import Image

def rgb565(r, g, b):
    v = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
    return ((v & 255) << 8) | (v >> 8)          # byte order as in frontpanels.h

def main():
    out, items = sys.argv[1], sys.argv[2:]
    lines = ["// SPDX-License-Identifier: MPL-2.0", "// 0.6 LCD photographs (tools/panel_image.py): RGB565 byte order, indexed 8-bit."]
    for item in items:
        name, path = item.split("=", 1)
        im = Image.open(path).convert("RGB")
        assert im.size == (240, 80), (path, im.size)
        q = im.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
        pal = q.getpalette()[:3 * 128]
        lines.append("static const uint16_t pal_%s[]={%s};" % (name, ",".join(str(rgb565(*pal[i:i + 3])) for i in range(0, len(pal), 3))))
        px = list(q.getdata())
        rows = [",".join(str(p) for p in px[i:i + 64]) for i in range(0, len(px), 64)]
        lines.append("static const uint8_t pixels_%s[]={\n%s\n};" % (name, ",\n".join(rows)))
    open(out, "w").write("\n".join(lines) + "\n")

if __name__ == "__main__":
    main()
