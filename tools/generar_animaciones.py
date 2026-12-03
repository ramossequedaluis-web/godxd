#!/usr/bin/env python3
"""Generate DS animation frames from the user's indexed/RGB/RGBA PNG spritesheet."""
from pathlib import Path
from PIL import Image

sheet = Image.open("source/gfx/personaje.png").convert("RGBA")
sheet_w, sheet_h = sheet.size
pixels = sheet.load()
CELL, FW, FH = 80, 32, 56

def make_frames(coords):
    frames = []
    for row, col in coords:
        x0, y0 = col * CELL, row * CELL
        points = [
            (x, y)
            for y in range(y0, min(y0 + CELL, sheet_h))
            for x in range(x0, min(x0 + CELL, sheet_w))
            if pixels[x, y][3] >= 16
        ]
        if not points:
            continue
        minx = min(x for x, y in points)
        maxx = max(x for x, y in points)
        miny = min(y for x, y in points)
        maxy = max(y for x, y in points)
        sw, sh = maxx - minx + 1, maxy - miny + 1
        scale = min(FW / sw, FH / sh, 1.0)
        dw, dh = max(1, round(sw * scale)), max(1, round(sh * scale))
        crop = sheet.crop((minx, miny, maxx + 1, maxy + 1))
        crop = crop.resize((dw, dh), Image.Resampling.NEAREST)
        frame = Image.new("RGBA", (FW, FH), (0, 0, 0, 0))
        frame.alpha_composite(crop, ((FW - dw) // 2, FH - dh))
        frames.append(list(frame.getdata()))
    return frames

groups = {
    "SALTO": make_frames([(1, c) for c in range(12)]),
    "ATAQUE": make_frames([(r, c) for r in (2, 3) for c in range(7)]),
    "DANO": make_frames([(4, c) for c in range(7)]),
}
if any(not frames for frames in groups.values()):
    raise SystemExit(f"Faltan fotogramas: { {k: len(v) for k, v in groups.items()} }")

out = Path("source/gfx/animaciones.h")
with out.open("w", encoding="utf-8") as f:
    f.write("#pragma once\n#include <nds.h>\n#define ANIM_W 32\n#define ANIM_H 56\n")
    for name, frames in groups.items():
        f.write(f"#define {name}_FRAMES {len(frames)}\n")
        f.write(f"static const u16 anim_{name.lower()}[{len(frames)}][ANIM_W*ANIM_H] = {{\n")
        for frame in frames:
            vals = [
                "0" if a < 16 else f"ARGB16(1,{r*31//255},{g*31//255},{b*31//255})"
                for r, g, b, a in frame
            ]
            f.write("{" + ",".join(vals) + "},\n")
        f.write("};\n")
print("Animaciones generadas:", {k: len(v) for k, v in groups.items()})
