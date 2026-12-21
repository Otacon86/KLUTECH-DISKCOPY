#!/usr/bin/env python3
"""GENICONS.PY - SVG->PNG->ICO Asset-Pipeline (Otacon86 / KLUTECH)"""
import os, struct, zlib, xml.etree.ElementTree as ET
from ICOND1 import WIN16_PALETTE, CHAR_TO_IDX, ICONS_PART1
from ICOND2 import ICONS_PART2

ALL_ICONS = dict(ICONS_PART1, **ICONS_PART2)
HEX_TO_IDX = {"#{:02X}{:02X}{:02X}".format(r, g, b): i for i, (r, g, b) in enumerate(WIN16_PALETTE)}

def write_svg(name, rows, path):
    lines = ['<?xml version="1.0" encoding="UTF-8"?>',
             '<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16" viewBox="0 0 16 16" shape-rendering="crispEdges">',
             f'  <!-- Icon: {name} (Otacon86 / KLUTECH) -->']
    for y, row in enumerate(rows):
        x = 0
        while x < 16:
            ch = row[x]
            if ch == '.': x += 1; continue
            w = 1
            while x + w < 16 and row[x + w] == ch: w += 1
            r, g, b = WIN16_PALETTE[CHAR_TO_IDX[ch]]
            lines.append(f'  <rect x="{x}" y="{y}" width="{w}" height="1" fill="#' f'{r:02X}{g:02X}{b:02X}" />')
            x += w
    lines.append('</svg>')
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")

def rasterize_svg(path, size):
    root = ET.parse(path).getroot()
    vb = root.attrib.get("viewBox", "0 0 16 16").split()
    sx, sy = size / float(vb[2]), size / float(vb[3])
    grid = [[None for _ in range(size)] for _ in range(size)]
    for elem in root:
        if elem.tag.split("}")[-1] == "rect":
            fill = elem.attrib.get("fill", "").upper()
            if fill in HEX_TO_IDX:
                idx = HEX_TO_IDX[fill]
                rx, ry = float(elem.attrib.get("x", "0")) * sx, float(elem.attrib.get("y", "0")) * sy
                rw, rh = float(elem.attrib.get("width", "0")) * sx, float(elem.attrib.get("height", "0")) * sy
                for py in range(max(0, int(round(ry))), min(size, int(round(ry + rh)))):
                    for px in range(max(0, int(round(rx))), min(size, int(round(rx + rw)))):
                        grid[py][px] = idx
    return grid

def write_png(grid, path):
    h, w = len(grid), len(grid[0])
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            idx = grid[y][x]
            raw.extend((0, 0, 0, 0) if idx is None else (*WIN16_PALETTE[idx], 255))
    def chk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(raw), 9)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chk(b"IHDR", ihdr) + chk(b"IDAT", idat) + chk(b"IEND", b""))

def build_dib(grid):
    h, w = len(grid), len(grid[0])
    x_bytes, a_bytes = ((w * 4 + 31) // 32) * 4, ((w * 1 + 31) // 32) * 4
    bih = struct.pack("<IIIHHIIIIII", 40, w, h * 2, 1, 4, 0, (x_bytes + a_bytes) * h, 0, 0, 16, 16)
    pal = bytearray()
    for r, g, b in WIN16_PALETTE: pal.extend((b, g, r, 0))
    xor_b, and_b = bytearray(), bytearray()
    for y in range(h - 1, -1, -1):
        x_row, a_row = bytearray(x_bytes), bytearray(a_bytes)
        for x in range(w):
            idx = grid[y][x]
            px = 0 if idx is None else (idx & 0x0F)
            if (x % 2) == 0: x_row[x // 2] |= (px << 4)
            else: x_row[x // 2] |= px
            if idx is None: a_row[x // 8] |= (0x80 >> (x % 8))
        xor_b.extend(x_row); and_b.extend(a_row)
    return bih + bytes(pal) + bytes(xor_b) + bytes(and_b)

def write_ico(grids, path):
    hdr = struct.pack("<HHH", 0, 1, len(grids))
    ents, payload = bytearray(), bytearray()
    off = 6 + 16 * len(grids)
    for g in grids:
        h, w = len(g), len(g[0])
        dib = build_dib(g)
        ents.extend(struct.pack("<BBBBHHII", w, h, 16, 0, 1, 4, len(dib), off))
        payload.extend(dib)
        off += len(dib)
    with open(path, "wb") as f:
        f.write(hdr + bytes(ents) + bytes(payload))

def validate_ico(path):
    data = open(path, "rb").read()
    res, typ, cnt = struct.unpack_from("<HHH", data, 0)
    assert res == 0 and typ == 1 and cnt == 2
    for i in range(cnt):
        w, h, cols, _, planes, bpp, sz, off = struct.unpack_from("<BBBBHHII", data, 6 + i * 16)
        assert w in (16, 32) and h == w and cols == 16 and planes == 1 and bpp == 4
        bih = struct.unpack_from("<IIIHHIIIIII", data, off)
        assert bih[0] == 40 and bih[1] == w and bih[2] == h * 2 and bih[4] == 4 and bih[5] == 0

def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    svg_dir = os.path.join(root, "RES", "ICONS", "SVG")
    png16_dir = os.path.join(root, "RES", "ICONS", "PNG", "16X16")
    png32_dir = os.path.join(root, "RES", "ICONS", "PNG", "32X32")
    ico_dir = os.path.join(root, "RES", "ICONS", "WIN9X")
    for d in (svg_dir, png16_dir, png32_dir, ico_dir): os.makedirs(d, exist_ok=True)
    for name, rows in ALL_ICONS.items():
        svg_p = os.path.join(svg_dir, f"{name}.SVG")
        p16_p = os.path.join(png16_dir, f"{name}.PNG")
        p32_p = os.path.join(png32_dir, f"{name}.PNG")
        ico_p = os.path.join(ico_dir, f"{name}.ICO")
        write_svg(name, rows, svg_p)
        g16, g32 = rasterize_svg(svg_p, 16), rasterize_svg(svg_p, 32)
        write_png(g16, p16_p)
        write_png(g32, p32_p)
        write_ico([g16, g32], ico_p)
        validate_ico(ico_p)
        print(f"[OK] {name}: SVG, PNG, ICO ({os.path.getsize(ico_p)} B)")

if __name__ == "__main__": main()
