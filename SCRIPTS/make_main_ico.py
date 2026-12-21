import os
import struct
from PIL import Image, ImageDraw


def draw_icon_frame(size):
    """Draw a crisp Win9x-style floppy disk + cyan copy arrow."""
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    if size == 16:
        d.rectangle([1, 1, 14, 14], fill=(24, 72, 160, 255), outline=(10, 28, 70, 255))
        d.point((14, 1), fill=(0, 0, 0, 0))
        d.point((13, 1), fill=(10, 28, 70, 255))
        d.point((14, 2), fill=(10, 28, 70, 255))
        d.rectangle([4, 1, 11, 6], fill=(208, 212, 220, 255), outline=(96, 104, 118, 255))
        d.rectangle([8, 2, 10, 5], fill=(24, 48, 96, 255))
        d.rectangle([3, 9, 12, 14], fill=(240, 240, 244, 255), outline=(140, 144, 156, 255))
        d.line([(4, 11), (11, 11)], fill=(170, 174, 184, 255))
        d.line([(4, 13), (11, 13)], fill=(170, 174, 184, 255))
        d.rectangle([4, 7, 10, 9], fill=(0, 238, 224, 255), outline=(0, 96, 112, 255))
        d.polygon([(9, 5), (13, 8), (9, 11)], fill=(0, 238, 224, 255), outline=(0, 96, 112, 255))
        d.rectangle([5, 8, 9, 8], fill=(0, 238, 224, 255))
    else:
        s = size / 32.0
        sc = lambda v: int(round(v * s))
        bx0, by0, bx1, by1 = sc(2), sc(2), sc(29), sc(30)
        d.rectangle([bx0, by0, bx1, by1], fill=(24, 76, 168, 255), outline=(10, 28, 68, 255))
        d.line([(bx0 + 1, by0 + 1), (bx1 - sc(5), by0 + 1)], fill=(68, 132, 224, 255))
        d.line([(bx0 + 1, by0 + 1), (bx0 + 1, by1 - 1)], fill=(68, 132, 224, 255))
        cut = sc(5)
        d.polygon([(bx1 - cut + 1, by0), (bx1, by0), (bx1, by0 + cut - 1)], fill=(0, 0, 0, 0))
        d.line([(bx1 - cut, by0), (bx1, by0 + cut)], fill=(10, 28, 68, 255), width=max(1, sc(1)))
        d.rectangle([sc(4), sc(26), sc(6), sc(28)], fill=(16, 44, 104, 255))
        sx0, sy0, sx1, sy1 = sc(9), sc(2), sc(22), sc(12)
        d.rectangle([sx0, sy0, sx1, sy1], fill=(208, 212, 222, 255), outline=(88, 94, 108, 255))
        d.line([(sx0 + 1, sy0 + 1), (sx1 - 1, sy0 + 1)], fill=(240, 242, 248, 255))
        d.rectangle([sc(16), sc(4), sc(20), sc(10)], fill=(24, 48, 96, 255), outline=(64, 72, 92, 255))
        lx0, ly0, lx1, ly1 = sc(6), sc(19), sc(25), sc(29)
        d.rectangle([lx0, ly0, lx1, ly1], fill=(242, 242, 246, 255), outline=(128, 132, 144, 255))
        d.rectangle([lx0 + 1, ly0 + 1, lx1 - 1, ly0 + max(2, sc(2))], fill=(0, 148, 128, 255))
        for ly in (sc(24), sc(26), sc(28)):
            if ly < ly1:
                d.line([(lx0 + sc(2), ly), (lx1 - sc(2), ly)], fill=(176, 180, 192, 255))
        pts = [(sc(7), sc(14)), (sc(17), sc(14)), (sc(17), sc(11)), (sc(25), sc(16)),
               (sc(17), sc(21)), (sc(17), sc(18)), (sc(7), sc(18))]
        d.polygon(pts, fill=(0, 240, 224, 255), outline=(0, 72, 88, 255))
        d.line([(sc(8), sc(15)), (sc(18), sc(15))], fill=(180, 255, 250, 255))
    return img


def build_dib_8bpp(img):
    w, h = img.size
    px = img.convert("RGBA").load()
    seen, opaque = set(), []
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a >= 128 and (r, g, b) not in seen:
                seen.add((r, g, b))
                opaque.append((r, g, b))
    palette = ([(0, 0, 0)] + opaque[:255] + [(0, 0, 0)] * 256)[:256]
    c2i = {c: i for i, c in enumerate(palette) if i > 0}
    xs, as_ = ((w * 8 + 31) // 32) * 4, ((w + 31) // 32) * 4
    xor_b, and_b = bytearray(), bytearray()
    for y in range(h - 1, -1, -1):
        xr, ar = bytearray(xs), bytearray(as_)
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < 128:
                ar[x // 8] |= (0x80 >> (x % 8))
            else:
                xr[x] = c2i.get((r, g, b), 1)
        xor_b.extend(xr)
        and_b.extend(ar)
    bih = struct.pack("<IIIHHIIIIII", 40, w, h * 2, 1, 8, 0, len(xor_b) + len(and_b), 0, 0, 256, 0)
    pal = b"".join(struct.pack("<BBBB", b, g, r, 0) for r, g, b in palette)
    return bih + pal + bytes(xor_b) + bytes(and_b)


def write_ico_dib(images, ico_path):
    hdr = struct.pack("<HHH", 0, 1, len(images))
    ents, body = bytearray(), bytearray()
    off = 6 + 16 * len(images)
    for img in images:
        w, h = img.size
        dib = build_dib_8bpp(img)
        ents.extend(struct.pack("<BBBBHHII", w, h, 0, 0, 1, 8, len(dib), off))
        body.extend(dib)
        off += len(dib)
    with open(ico_path, "wb") as f:
        f.write(hdr + bytes(ents) + bytes(body))


def validate_ico(ico_path, expected_sizes):
    data = open(ico_path, "rb").read()
    rsv, typ, cnt = struct.unpack_from("<HHH", data, 0)
    assert rsv == 0 and typ == 1 and cnt == len(expected_sizes)
    out = []
    for i in range(cnt):
        w, h, _, _, pl, bpp, sz, off = struct.unpack_from("<BBBBHHII", data, 6 + i * 16)
        assert not data[off:off + 4].startswith(b"\x89PNG"), "PNG header forbidden"
        bih = struct.unpack_from("<IIIHHIIIIII", data, off)
        assert bih[0] == 40 and bih[1] == w and bih[2] == h * 2 and bih[3] == 1 and bih[4] == 8 and bih[5] == 0
        assert pl == 1 and bpp == 8
        out.append((w, h, bpp, sz))
    assert [x[0] for x in out] == expected_sizes
    return out, len(data)


def create_main_ico():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    ico_dir = os.path.join(root, "RES", "ICONS", "WIN9X")
    os.makedirs(ico_dir, exist_ok=True)
    sizes = [16, 32, 48]
    ico_path = os.path.join(ico_dir, "MAIN.ICO")
    write_ico_dib([draw_icon_frame(sz) for sz in sizes], ico_path)
    out, total = validate_ico(ico_path, sizes)
    print(f"OK: {ico_path} ({total} bytes) - DIB/BMP: {out}")


if __name__ == "__main__":
    create_main_ico()
