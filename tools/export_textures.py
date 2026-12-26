#!/usr/bin/env python3
"""Export Armored Core (PS1) disc TIM textures as RGBA8 PNGs for upscaling and HD texture packs.

Uses the exact same FNV-1a + splitmix64 hash and filename layout as backend/psxgpu_tex.c:
  - 4-bit / 8-bit paletted: <tex_hash:016x>-<clut_hash:016x>.png
  - 15-bit direct:          <tex_hash:016x>.png

Subfolders stay within depth 2 so upscaled folders can be copied straight into textures/:
  - RTIM/
  - MENU_TIM/
  - MIS/
  - PARTS/<ARCHIVE>/

Usage:
    python3 tools/export_textures.py [--assets assets/ac1] --out <DIR> [--include-paintable]
"""

from __future__ import annotations

import argparse
import csv
import glob
import os
import struct
import sys
import zlib


def fnv_mix16(h: int, v: int) -> int:
    h ^= v & 0xFF
    h = (h * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    h ^= (v >> 8) & 0xFF
    h = (h * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


def splitmix64(x: int) -> int:
    x = ((x ^ (x >> 30)) * 0xBF58476D1CE4E5B9) & 0xFFFFFFFFFFFFFFFF
    x = ((x ^ (x >> 27)) * 0x94D049BB133111EB) & 0xFFFFFFFFFFFFFFFF
    return (x ^ (x >> 31)) & 0xFFFFFFFFFFFFFFFF


def compute_hash(mode: int, rw: int, rh: int, pix_words: tuple[int, ...],
                 clut_words: list[int] | None) -> tuple[int, int]:
    h = 14695981039346656037
    h = fnv_mix16(h, mode)
    h = fnv_mix16(h, rw)
    h = fnv_mix16(h, rh)
    for w in pix_words:
        h = fnv_mix16(h, w)
    tex_hash = splitmix64(h)

    if mode in (0, 1) and clut_words is not None:
        ch = 14695981039346656037
        for w in clut_words:
            ch = fnv_mix16(ch, w)
        clut_hash = splitmix64(ch)
    else:
        clut_hash = 0
    return tex_hash, clut_hash


def decode_rgba(mode: int, rw: int, rh: int, dw: int, pix_words: tuple[int, ...],
                clut_words: list[int] | None) -> tuple[bytes, int]:
    out = bytearray(rw * rh * 4)
    has_opaque = False
    has_semi = False

    if mode == 0:
        assert clut_words is not None
        for y in range(rh):
            row_off = y * dw
            out_off = y * rw * 4
            for xw in range(dw):
                word = pix_words[row_off + xw]
                for nib in range(4):
                    idx = (word >> (nib * 4)) & 0xF
                    t = clut_words[idx]
                    p = out_off + (xw * 4 + nib) * 4
                    if t != 0:
                        r5 = t & 31
                        g5 = (t >> 5) & 31
                        b5 = (t >> 10) & 31
                        out[p] = (r5 << 3) | (r5 >> 2)
                        out[p + 1] = (g5 << 3) | (g5 >> 2)
                        out[p + 2] = (b5 << 3) | (b5 >> 2)
                        out[p + 3] = 255
                        if t & 0x8000:
                            has_semi = True
                        else:
                            has_opaque = True
    elif mode == 1:
        assert clut_words is not None
        for y in range(rh):
            row_off = y * dw
            out_off = y * rw * 4
            for xw in range(dw):
                word = pix_words[row_off + xw]
                for bidx in range(2):
                    idx = (word >> (bidx * 8)) & 0xFF
                    t = clut_words[idx]
                    p = out_off + (xw * 2 + bidx) * 4
                    if t != 0:
                        r5 = t & 31
                        g5 = (t >> 5) & 31
                        b5 = (t >> 10) & 31
                        out[p] = (r5 << 3) | (r5 >> 2)
                        out[p + 1] = (g5 << 3) | (g5 >> 2)
                        out[p + 2] = (b5 << 3) | (b5 >> 2)
                        out[p + 3] = 255
                        if t & 0x8000:
                            has_semi = True
                        else:
                            has_opaque = True
    else:
        for y in range(rh):
            row_off = y * dw
            out_off = y * rw * 4
            for x in range(rw):
                t = pix_words[row_off + x]
                p = out_off + x * 4
                if t != 0:
                    r5 = t & 31
                    g5 = (t >> 5) & 31
                    b5 = (t >> 10) & 31
                    out[p] = (r5 << 3) | (r5 >> 2)
                    out[p + 1] = (g5 << 3) | (g5 >> 2)
                    out[p + 2] = (b5 << 3) | (b5 >> 2)
                    out[p + 3] = 255
                    if t & 0x8000:
                        has_semi = True
                    else:
                        has_opaque = True

    if has_semi and has_opaque:
        semi_class = 2
    elif has_semi:
        semi_class = 1
    else:
        semi_class = 0
    return bytes(out), semi_class


def png_chunk(chunk_type: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(chunk_type)
    crc = zlib.crc32(data, crc) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + chunk_type + data + struct.pack(">I", crc)


def encode_png_rgba(w: int, h: int, rgba: bytes) -> bytes:
    stride = w * 4
    raw = bytearray((stride + 1) * h)
    for y in range(h):
        dst_off = y * (stride + 1)
        src_off = y * stride
        raw[dst_off] = 0  # filter type None
        raw[dst_off + 1 : dst_off + 1 + stride] = rgba[src_off : src_off + stride]
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(raw), level=6)
    return (
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", ihdr)
        + png_chunk(b"IDAT", idat)
        + png_chunk(b"IEND", b"")
    )


def grayscale_clut(mode: int) -> list[int]:
    if mode == 0:
        return [0] + [((i * 2) | ((i * 2) << 5) | ((i * 2) << 10)) for i in range(1, 16)]
    out = [0]
    for i in range(1, 256):
        c5 = i >> 3
        out.append(c5 | (c5 << 5) | (c5 << 10))
    return out


def parse_tims(data: bytes):
    pos = 0
    n = len(data)
    while pos + 20 <= n:
        magic, flags = struct.unpack_from("<II", data, pos)
        if magic == 0x10 and (flags & ~0x0B) == 0 and (flags & 3) in (0, 1, 2):
            p = pos + 8
            bpp = flags & 3
            has_clut = (flags & 8) != 0
            clut_rows: list[list[int]] = []
            ok = True
            if has_clut:
                if p + 12 > n:
                    ok = False
                else:
                    csize, _cx, _cy, cw, ch = struct.unpack_from("<IHHHH", data, p)
                    if csize != 12 + cw * ch * 2 or cw == 0 or ch == 0 or ch > 256 or p + csize > n:
                        ok = False
                    else:
                        need = 16 if bpp == 0 else 256
                        for r in range(ch):
                            row = list(struct.unpack_from(f"<{cw}H", data, p + 12 + r * cw * 2))
                            for c0 in range(0, cw, need):
                                seg = row[c0 : c0 + need]
                                if len(seg) < need:
                                    seg.extend([0] * (need - len(seg)))
                                clut_rows.append(seg)
                        p += csize
            if ok and p + 12 <= n:
                psize, dx, dy, dw, dh = struct.unpack_from("<IHHHH", data, p)
                if psize == 12 + dw * dh * 2 and 0 < dw <= 512 and 0 < dh <= 512 and p + psize <= n:
                    shift = 2 if bpp == 0 else (1 if bpp == 1 else 0)
                    rw = dw << shift
                    rh = dh
                    pix = struct.unpack_from(f"<{dw * dh}H", data, p + 12)
                    yield bpp, rw, rh, dw, dx, dy, pix, clut_rows
                    pos = p + psize
                    continue
        pos += 4


def category_for_archive(rel_gg: str) -> tuple[str, str]:
    base = os.path.splitext(os.path.basename(rel_gg))[0]
    if base == "RTIM":
        return "RTIM", base
    if base == "MENU_TIM":
        return "MENU_TIM", base
    if base == "MIS":
        return "MIS", base
    return os.path.join("PARTS", base), base


def main() -> int:
    ap = argparse.ArgumentParser(description="Export Armored Core PS1 TIM textures as PNGs.")
    ap.add_argument("--assets", default="assets/ac1", help="Path to extracted assets/ac1 directory")
    ap.add_argument("--out", required=True, help="Destination directory for exported PNGs")
    ap.add_argument("--include-paintable", action="store_true",
                    help="Also export unpaletted dynamic-paint CORE/LEG/ARMS/HEAD TIMs with grayscale ramp")
    args = ap.parse_args()

    gg_dir = os.path.join(args.assets, "disc", "GG")
    if not os.path.isdir(gg_dir):
        sys.exit(f"error: directory not found: {gg_dir}")

    archives = sorted(glob.glob(os.path.join(gg_dir, "**", "*.T"), recursive=True))
    if not archives:
        sys.exit(f"error: no .T archives found under {gg_dir}")

    os.makedirs(args.out, exist_ok=True)
    seen: set[tuple[int, int]] = set()
    rows: list[list[object]] = []
    counts: dict[str, int] = {}
    dupes = 0
    skipped_unpaletted = 0

    for arc_path in archives:
        rel_gg = os.path.relpath(arc_path, gg_dir)
        subdir, arc_name = category_for_archive(rel_gg)
        data = open(arc_path, "rb").read()
        for tim_idx, (bpp, rw, rh, dw, dx, dy, pix, clut_rows) in enumerate(parse_tims(data)):
            if bpp == 2:
                th, ch = compute_hash(bpp, rw, rh, pix, None)
                key = (th, ch)
                if key in seen:
                    dupes += 1
                    continue
                seen.add(key)
                rgba, semi_class = decode_rgba(bpp, rw, rh, dw, pix, None)
                fname = f"{th:016x}.png"
                rel_out = os.path.join(subdir, fname)
                full_out = os.path.join(args.out, rel_out)
                os.makedirs(os.path.dirname(full_out), exist_ok=True)
                with open(full_out, "wb") as f:
                    f.write(encode_png_rgba(rw, rh, rgba))
                counts[subdir] = counts.get(subdir, 0) + 1
                rows.append([rel_out.replace("\\", "/"), arc_name, tim_idx, -1, 15, rw, rh, dx, dy, semi_class])
            elif clut_rows:
                for clut_idx, crow in enumerate(clut_rows):
                    th, ch = compute_hash(bpp, rw, rh, pix, crow)
                    key = (th, ch)
                    if key in seen:
                        dupes += 1
                        continue
                    seen.add(key)
                    rgba, semi_class = decode_rgba(bpp, rw, rh, dw, pix, crow)
                    fname = f"{th:016x}-{ch:016x}.png"
                    rel_out = os.path.join(subdir, fname)
                    full_out = os.path.join(args.out, rel_out)
                    os.makedirs(os.path.dirname(full_out), exist_ok=True)
                    with open(full_out, "wb") as f:
                        f.write(encode_png_rgba(rw, rh, rgba))
                    counts[subdir] = counts.get(subdir, 0) + 1
                    bpp_bits = 4 if bpp == 0 else 8
                    rows.append([rel_out.replace("\\", "/"), arc_name, tim_idx, clut_idx, bpp_bits, rw, rh, dx, dy, semi_class])
            elif args.include_paintable:
                th, _ = compute_hash(bpp, rw, rh, pix, None)
                key = (th, 0xFFFFFFFFFFFFFFFF)
                if key in seen:
                    dupes += 1
                    continue
                seen.add(key)
                gray = grayscale_clut(bpp)
                rgba, semi_class = decode_rgba(bpp, rw, rh, dw, pix, gray)
                unpal_dir = os.path.join("unpaletted", arc_name)
                fname = f"{th:016x}.png"
                rel_out = os.path.join(unpal_dir, fname)
                full_out = os.path.join(args.out, rel_out)
                os.makedirs(os.path.dirname(full_out), exist_ok=True)
                with open(full_out, "wb") as f:
                    f.write(encode_png_rgba(rw, rh, rgba))
                counts[unpal_dir] = counts.get(unpal_dir, 0) + 1
                bpp_bits = 4 if bpp == 0 else 8
                rows.append([rel_out.replace("\\", "/"), arc_name, tim_idx, -1, bpp_bits, rw, rh, dx, dy, semi_class])
            else:
                skipped_unpaletted += 1

    manifest_path = os.path.join(args.out, "manifest.csv")
    with open(manifest_path, "w", newline="", encoding="utf-8") as mf:
        w = csv.writer(mf)
        w.writerow(["rel_path", "archive", "tim_index", "clut_index", "bpp", "width", "height", "vram_x", "vram_y", "semi_class"])
        w.writerows(rows)

    print(f"Exported {len(rows)} unique PNG texture(s) to {args.out}")
    for k in sorted(counts):
        print(f"  {k:24s}: {counts[k]:4d}")
    print(f"Duplicates skipped: {dupes}")
    if skipped_unpaletted:
        print(f"Unpaletted dynamic-paint TIMs skipped (use --include-paintable to export): {skipped_unpaletted}")
    print(f"Manifest: {manifest_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
