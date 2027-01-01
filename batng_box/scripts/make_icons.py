#!/usr/bin/env python3
"""生成 batng_box 应用图标（纯标准库，无第三方依赖）。

输出：
  resources/icons/app-256.png
  resources/icons/app-512.png
  resources/icons/app.ico   (256x256，PNG 压缩的 ICO)
"""

import math
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, "resources", "icons")

C_TOP = (0x35, 0xB0, 0xFF)
C_BOTTOM = (0x6A, 0x5C, 0xFF)
C_GLYPH = (0x08, 0x13, 0x1F)


def lerp(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def rounded_rect(px, py, x0, y0, x1, y1, r):
    if px < x0 or px > x1 or py < y0 or py > y1:
        return False
    cx = min(max(px, x0 + r), x1 - r)
    cy = min(max(py, y0 + r), y1 - r)
    dx = px - cx
    dy = py - cy
    return dx * dx + dy * dy <= r * r


def glyph_mask(px, py, s):
    """锁形图案（像素坐标，s 为画布边长）"""
    body = rounded_rect(px, py, 0.295 * s, 0.470 * s, 0.705 * s, 0.790 * s, 0.060 * s)
    cx, cy, rad, thick = 0.5 * s, 0.470 * s, 0.155 * s, 0.052 * s
    arc = py <= cy and abs(math.hypot(px - cx, py - cy) - rad) <= thick / 2
    posts = ((0.290 * s <= px <= 0.290 * s + thick and 0.330 * s <= py <= cy)
             or (0.705 * s - thick <= px <= 0.705 * s and 0.330 * s <= py <= cy))

    kx, ky = 0.5 * s, 0.615 * s
    keyhole = (math.hypot(px - kx, py - ky) <= 0.042 * s
               or (abs(px - kx) <= 0.018 * s and ky <= py <= 0.705 * s))

    if body or arc or posts:
        return not keyhole
    return False


def render(size, ss=3):
    """返回 (rgb 字节串, alpha 字节串)"""
    rgb = bytearray(size * size * 3)
    alpha = bytearray(size * size)
    total = ss * ss

    for y in range(size):
        for x in range(size):
            hits = 0
            acc = [0.0, 0.0, 0.0]
            for sy in range(ss):
                for sx in range(ss):
                    px = x + (sx + 0.5) / ss
                    py = y + (sy + 0.5) / ss
                    if not rounded_rect(px, py, 0, 0, size, size, 0.235 * size):
                        continue
                    hits += 1
                    t = (px / size + py / size) / 2.0
                    color = C_GLYPH if glyph_mask(px, py, size) else lerp(C_TOP, C_BOTTOM, min(1.0, max(0.0, t)))
                    acc[0] += color[0]
                    acc[1] += color[1]
                    acc[2] += color[2]
            idx = y * size + x
            if hits == 0:
                continue
            for c in range(3):
                rgb[idx * 3 + c] = int(round(acc[c] / hits))
            alpha[idx] = int(round(255 * hits / total))
    return bytes(rgb), bytes(alpha)


def write_png(path, size, data):
    rgb, alpha = data
    raw = bytearray()
    for y in range(size):
        raw.append(0)
        for x in range(size):
            i = y * size + x
            raw.extend(rgb[i * 3:i * 3 + 3])
            raw.append(alpha[i])

    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload
                + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    header = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)  # 8bit RGBA
    png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
           + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(png)
    return png


def write_ico(path, png_bytes, size):
    header = struct.pack("<HHH", 0, 1, 1)
    entry = struct.pack("<BBBBHHII", 0 if size >= 256 else size, 0 if size >= 256 else size,
                        0, 0, 1, 32, len(png_bytes), 22)
    with open(path, "wb") as f:
        f.write(header + entry + png_bytes)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    png256 = write_png(os.path.join(OUT_DIR, "app-256.png"), 256, render(256, ss=3))
    write_png(os.path.join(OUT_DIR, "app-512.png"), 512, render(512, ss=2))
    write_ico(os.path.join(OUT_DIR, "app.ico"), png256, 256)
    print("icons written to", OUT_DIR)


if __name__ == "__main__":
    main()
