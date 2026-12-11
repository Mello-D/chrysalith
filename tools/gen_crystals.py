#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The crystals' art: a generated sprite sheet per stone -> its pieces as true pixel art.

  gen_crystals.py [STONE ...]          (default: every assets/crystals/src/*.jpg)
  gen_crystals.py --icons [OUT.h]      the gem icons (each sheet's fourth piece, the cluster, at 0.55, smooth) -> app/ui/gem_icons.h

A source (assets/crystals/src/STONE.jpg, the user's, made with Gemini: LICENSING.md) is a 1024 x 1024 "pixel art" sheet:
four pieces in a row on a flat key colour (a tall point, a short point, a small base with a point, a cluster on a base).
The generator draws each art pixel as a block of about 8 x 8 screen pixels, blurred by the JPEG. This finds that grid
(the block size and offset that best explain the picture), takes each block's middle as one pixel, keys the background
out (the colour of the border), and cuts the pieces apart (connected parts, left to right).

Out (assets/crystals/out/): STONE_N.png (a piece at its native size, transparent around it) and STONE_sheet.png (the four,
4x, for looking at). Needs PIL and numpy.
"""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "assets/crystals/src"
OUT = ROOT / "assets/crystals/out"


def grid(a):
    """the block size and offset (x and y the same) that rebuild the picture best from one sample a block"""
    h, w, _ = a.shape
    g = a.astype(np.float32)
    # a band through the pieces (the busiest rows), so the flat key doesn't decide it
    busy = np.abs(np.diff(g, axis=1)).sum(axis=(1, 2))
    y0 = int(np.argmax(np.convolve(busy, np.ones(256), "valid")))
    crop = g[y0:y0 + 256, 32:w - 32]
    best = None
    for s in np.arange(6.0, 12.01, 0.05):
        for o in np.arange(0.0, s, 0.5):
            n = int((crop.shape[1] - o) / s)
            m = int((crop.shape[0] - o) / s)
            cx = (o + s * (np.arange(n) + 0.5)).astype(int)
            cy = (o + s * (np.arange(m) + 0.5)).astype(int)
            samp = crop[cy][:, cx]
            ix = np.clip(((np.arange(crop.shape[1]) - o) / s).astype(int), 0, n - 1)
            iy = np.clip(((np.arange(crop.shape[0]) - o) / s).astype(int), 0, m - 1)
            err = np.abs(samp[iy][:, ix] - crop).mean()
            if best is None or err < best[0]:
                best = (err, s, o)
    # back to the whole picture's coordinates: the offset as found in the crop
    _, s, o = best
    return s, (o + 32) % s, (o + y0) % s


def sample(a, s, ox, oy):
    """each block's middle (the mean of its central half), as one pixel"""
    h, w, _ = a.shape
    n, m = int((w - ox) / s), int((h - oy) / s)
    out = np.zeros((m, n, 3), np.float32)
    r = max(1, int(s / 4))
    for j in range(m):
        cy = int(oy + s * (j + 0.5))
        for i in range(n):
            cx = int(ox + s * (i + 0.5))
            out[j, i] = a[cy - r:cy + r, cx - r:cx + r].reshape(-1, 3).mean(axis=0)
    return out


def pieces(px, key, thr):
    """the opaque parts, cut apart (4-connected), left to right; each its box and mask"""
    d = np.sqrt(((px - key) ** 2).sum(axis=2))
    solid = d > thr
    m, n = solid.shape
    lab = np.zeros((m, n), int)
    found = []
    for y in range(m):
        for x in range(n):
            if solid[y, x] and not lab[y, x]:
                k = len(found) + 1
                stack, pts = [(y, x)], []
                lab[y, x] = k
                while stack:
                    cy, cx = stack.pop()
                    pts.append((cy, cx))
                    for ny, nx in ((cy + 1, cx), (cy - 1, cx), (cy, cx + 1), (cy, cx - 1)):
                        if 0 <= ny < m and 0 <= nx < n and solid[ny, nx] and not lab[ny, nx]:
                            lab[ny, nx] = k
                            stack.append((ny, nx))
                found.append((k, pts))
    found = [f for f in found if len(f[1]) >= 40]        # specks of noise out
    out = []
    for k, pts in found:
        ys, xs = zip(*pts)
        out.append((min(xs), min(ys), max(xs) + 1, max(ys) + 1, lab == k))
    return sorted(out, key=lambda p: p[0])


def defringe(mask, d):
    """the edge's pixels still tinted by the key (the JPEG's blur mixed them): out, twice over"""
    m = mask.copy()
    for _ in range(2):
        pad = np.pad(m, 1)
        edge = m & ~(pad[:-2, 1:-1] & pad[2:, 1:-1] & pad[1:-1, :-2] & pad[1:-1, 2:])
        m &= ~(edge & (d < 200.0))
    return m


# the icons, in crystal.h's order (CRY_DIAMOND ..)
ICON_ORDER = ["diamond", "bismuth", "obsidian", "stibnite", "tourmaline", "black_opal", "pyrite", "amethyst_geode",
              "calcite"]


def shrink(im, f):
    """pixel art scaled by f: the colours box-averaged, then each pixel snapped to the piece's own; opaque by coverage"""
    a = np.asarray(im).astype(np.float32)
    w, h = max(1, round(im.width * f)), max(1, round(im.height * f))
    pal = np.unique(a[a[..., 3] > 0][:, :3].astype(np.uint8), axis=0).astype(np.float32)
    pm = a.copy()
    pm[..., :3] *= pm[..., 3:4] / 255
    s = np.asarray(Image.fromarray(pm.astype(np.uint8), "RGBA").resize((w, h), Image.BOX)).astype(np.float32)
    al = s[..., 3]
    col = s[..., :3] / np.maximum(al[..., None], 1) * 255
    idx = ((col.reshape(-1, 3)[:, None, :] - pal[None]) ** 2).sum(-1).argmin(1)
    out = np.zeros((h, w, 4), np.uint8)
    out[..., :3] = pal[idx].reshape(h, w, 3)
    out[..., 3] = np.where(al >= 110, 255, 0)
    return out


def icons(path):
    """every gem's cluster, shrunk smoothly (Lanczos, the colours premultiplied: no dark fringe) with its edge soft: a
    31-colour palette (0: see-through) and a 16-level coverage a pixel"""
    rows = ["/* Generated by tools/gen_crystals.py --icons from assets/crystals/src (the user's Gemini sheets): the gem",
            " * icons, the fourth piece of each sheet at 0.55, smooth (the edge soft: al 0..15). Do not edit. */",
            "#pragma once", "#include <stdint.h>", f"#define GEM_NICONS {len(ICON_ORDER)}u",
            "typedef struct { uint8_t w, h; uint16_t pal[32]; const uint8_t *px, *al; } gem_icon_t;"]
    defs = []
    for n, st in enumerate(ICON_ORDER):
        im = Image.open(OUT / f"{st}_3.png").convert("RGBA")
        a = np.asarray(im).astype(np.float32)
        a[..., :3] *= a[..., 3:4] / 255.0
        big = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGBA")
        w, h = round(im.width * 0.55), round(im.height * 0.55)
        sm = np.asarray(big.resize((w, h), Image.LANCZOS)).astype(np.float32)
        al = np.clip(sm[..., 3], 0, 255)
        col = np.clip(sm[..., :3] / np.maximum(al[..., None], 1) * 255, 0, 255).astype(np.uint8)
        q = Image.fromarray(col, "RGB").quantize(31, method=Image.MEDIANCUT, dither=Image.Dither.NONE)
        pal = q.getpalette()[:93]
        ix = np.asarray(q).astype(int) + 1
        a16 = np.rint(al / 17.0).astype(int)
        ix[a16 == 0] = 0
        p565 = [0] + [((pal[3 * i] >> 3) << 11) | ((pal[3 * i + 1] >> 2) << 5) | (pal[3 * i + 2] >> 3) for i in range(31)]
        for name, arr in (("PX", ix), ("AL", a16)):
            flat = arr.flatten().tolist()
            if name == "AL":                                  # (2026-12-11: two alphas a byte, the even pixel in the low nibble: 3.3 KB of the app slot)
                flat = [flat[i] | (flat[i + 1] if i + 1 < len(flat) else 0) << 4 for i in range(0, len(flat), 2)]
            rows.append(f"static const uint8_t GEM_{name}{n}[{len(flat)}] = {{")
            for k in range(0, len(flat), 32):
                rows.append("    " + ", ".join(str(v) for v in flat[k:k + 32]) + ",")
            rows.append("};")
        defs.append(f"    {{{w}, {h}, {{{', '.join(hex(v) for v in p565)}}}, GEM_PX{n}, GEM_AL{n}}},   /* {st} */")
    rows.append("static const gem_icon_t GEM_ICON[GEM_NICONS] = {")
    rows += defs
    rows.append("};")
    Path(path).write_text("\n".join(rows) + "\n")
    print(f"icons -> {path}")


def main():
    if sys.argv[1:2] == ["--icons"]:
        icons(sys.argv[2] if len(sys.argv) > 2 else ROOT / "app/ui/gem_icons.h")
        return
    stones = sys.argv[1:] or sorted(p.stem for p in SRC.glob("*.jpg"))
    OUT.mkdir(parents=True, exist_ok=True)
    for st in stones:
        a = np.asarray(Image.open(SRC / f"{st}.jpg").convert("RGB"))
        s, ox, oy = grid(a)
        px = sample(a, s, ox, oy)
        border = np.concatenate([px[0], px[-1], px[:, 0], px[:, -1]])
        key = np.median(border, axis=0)
        ps = pieces(px, key, 70.0)
        d = np.sqrt(((px - key) ** 2).sum(axis=2))
        ps = [(x0, y0, x1, y1, defringe(mask, d)) for x0, y0, x1, y1, mask in ps]
        imgs = []
        for i, (x0, y0, x1, y1, mask) in enumerate(ps):
            rgba = np.zeros((y1 - y0, x1 - x0, 4), np.uint8)
            rgba[..., :3] = np.clip(px[y0:y1, x0:x1], 0, 255).astype(np.uint8)
            rgba[..., 3] = mask[y0:y1, x0:x1] * 255
            im = Image.fromarray(rgba, "RGBA")
            im.save(OUT / f"{st}_{i}.png")
            imgs.append(im)
        W = sum(im.width for im in imgs) + 4 * (len(imgs) + 1)
        H = max(im.height for im in imgs) + 8
        sheet = Image.new("RGBA", (W, H), (24, 20, 40, 255))
        x = 4
        for im in imgs:
            sheet.alpha_composite(im, (x, H - 4 - im.height))
            x += im.width + 4
        sheet.resize((W * 4, H * 4), Image.NEAREST).save(OUT / f"{st}_sheet.png")
        print(f"{st}: block {s:.2f} px (offset {ox:.1f}, {oy:.1f}), {px.shape[1]} x {px.shape[0]}, key "
              f"{tuple(int(v) for v in key)}, pieces " + ", ".join(f"{im.width}x{im.height}" for im in imgs))


if __name__ == "__main__":
    main()
