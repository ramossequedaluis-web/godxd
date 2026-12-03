from PIL import Image
from pathlib import Path

sheet = Image.open("source/gfx/personaje.png").convert("RGBA")
CELL = 80
FRAME = (32, 56)

def make_frames(row_cols):
    result = []
    for row, col in row_cols:
        cell = sheet.crop((col*CELL, row*CELL, (col+1)*CELL, (row+1)*CELL))
        bounds = cell.getchannel("A").getbbox()
        if not bounds:
            continue
        sprite = cell.crop(bounds)
        sprite.thumbnail(FRAME, Image.Resampling.LANCZOS)
        frame = Image.new("RGBA", FRAME, (0, 0, 0, 0))
        frame.alpha_composite(sprite, ((FRAME[0]-sprite.width)//2, FRAME[1]-sprite.height))
        result.append(frame)
    return result

jump = make_frames([(1, c) for c in range(12)])
attack = make_frames([(r, c) for r in (2, 3) for c in range(7)])
damage = make_frames([(4, c) for c in range(7)])
groups = {"SALTO": jump, "ATAQUE": attack, "DANO": damage}
if any(not frames for frames in groups.values()):
    raise SystemExit("No se encontraron todos los grupos de animación.")

out = Path("source/gfx/animaciones.h")
with out.open("w", encoding="utf-8") as f:
    f.write("#pragma once\n#include <nds.h>\n#define ANIM_W 32\n#define ANIM_H 56\n")
    for name, frames in groups.items():
        f.write(f"#define {name}_FRAMES {len(frames)}\n")
        f.write(f"static const u16 anim_{name.lower()}[{len(frames)}][ANIM_W*ANIM_H] = {{\n")
        for frame in frames:
            pixels = []
            for r, g, b, a in frame.getdata():
                pixels.append("0" if a < 16 else f"ARGB16(1,{r*31//255},{g*31//255},{b*31//255})")
            f.write("{" + ",".join(pixels) + "},\n")
        f.write("};\n")
print("Animaciones extraídas:", {k: len(v) for k, v in groups.items()})
