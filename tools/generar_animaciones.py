#!/usr/bin/env python3
"""Extract the player's animation frames from the original RGBA PNG using only stdlib."""
import struct, zlib
from pathlib import Path

def read_png(path):
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit("Spritesheet is not a PNG")
    pos, chunks, width, height, bit_depth, color_type = 8, [], 0, 0, 0, 0
    while pos < len(data):
        n = struct.unpack(">I", data[pos:pos+4])[0]; pos += 4
        kind = data[pos:pos+4]; pos += 4
        chunk = data[pos:pos+n]; pos += n + 4
        if kind == b"IHDR":
            width, height, bit_depth, color_type, comp, filt, interlace = struct.unpack(">IIBBBBB", chunk)
            if bit_depth != 8 or color_type not in (2, 6) or interlace:
                raise SystemExit("PNG must be non-interlaced RGB/RGBA, 8-bit")
        elif kind == b"IDAT": chunks.append(chunk)
        elif kind == b"IEND": break
    bpp = 4 if color_type == 6 else 3
    raw = zlib.decompress(b"".join(chunks))
    stride = width*bpp
    rows, off, prev = [], 0, bytearray(stride)
    def paeth(a,b,c):
        p=a+b-c; pa=abs(p-a); pb=abs(p-b); pc=abs(p-c)
        return a if pa<=pb and pa<=pc else (b if pb<=pc else c)
    for y in range(height):
        ft=raw[off]; off+=1
        scan=bytearray(raw[off:off+stride]); off+=stride
        for i in range(stride):
            a=scan[i-bpp] if i>=bpp else 0
            b=prev[i]; c=prev[i-bpp] if i>=bpp else 0
            if ft==1: scan[i]=(scan[i]+a)&255
            elif ft==2: scan[i]=(scan[i]+b)&255
            elif ft==3: scan[i]=(scan[i]+((a+b)//2))&255
            elif ft==4: scan[i]=(scan[i]+paeth(a,b,c))&255
            elif ft!=0: raise SystemExit("Unsupported PNG filter")
        rows.append(scan); prev=scan
    pixels=[]
    for row in rows:
        out=[]
        for x in range(width):
            i=x*bpp; out.append((row[i],row[i+1],row[i+2],row[i+3] if bpp==4 else 255))
        pixels.append(out)
    return width,height,pixels

sheet_w,sheet_h,pix=read_png("source/gfx/personaje.png")
CELL, FW, FH = 80, 32, 56

def make_frames(coords):
    frames=[]
    for row,col in coords:
        x0,y0=col*CELL,row*CELL
        points=[(x,y) for y in range(y0,min(y0+CELL,sheet_h)) for x in range(x0,min(x0+CELL,sheet_w)) if pix[y][x][3]>=16]
        if not points: continue
        minx=min(x for x,y in points); maxx=max(x for x,y in points)
        miny=min(y for x,y in points); maxy=max(y for x,y in points)
        sw,sh=maxx-minx+1,maxy-miny+1
        scale=min(FW/sw,FH/sh,1.0)
        dw,dh=max(1,round(sw*scale)),max(1,round(sh*scale))
        frame=[[(0,0,0,0) for _ in range(FW)] for _ in range(FH)]
        ox=(FW-dw)//2; oy=FH-dh
        for yy in range(dh):
            sy=min(sh-1,int(yy/scale))
            for xx in range(dw):
                sx=min(sw-1,int(xx/scale))
                frame[oy+yy][ox+xx]=pix[miny+sy][minx+sx]
        frames.append(frame)
    return frames

groups={"SALTO":make_frames([(1,c) for c in range(12)]),
        "ATAQUE":make_frames([(r,c) for r in (2,3) for c in range(7)]),
        "DANO":make_frames([(4,c) for c in range(7)])}
if any(not v for v in groups.values()): raise SystemExit("Missing animation frames")
out=Path("source/gfx/animaciones.h")
with out.open("w",encoding="utf-8") as f:
    f.write("#pragma once\n#include <nds.h>\n#define ANIM_W 32\n#define ANIM_H 56\n")
    for name,frames in groups.items():
        f.write(f"#define {name}_FRAMES {len(frames)}\nstatic const u16 anim_{name.lower()}[{len(frames)}][ANIM_W*ANIM_H] = {{\n")
        for frame in frames:
            vals=[]
            for line in frame:
                for r,g,b,a in line:
                    vals.append("0" if a<16 else f"ARGB16(1,{r*31//255},{g*31//255},{b*31//255})")
            f.write("{"+",".join(vals)+"},\n")
        f.write("};\n")
print("Animation frames generated:", {k:len(v) for k,v in groups.items()})
