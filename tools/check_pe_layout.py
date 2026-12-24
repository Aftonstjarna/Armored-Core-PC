#!/usr/bin/env python3
"""Verify PE32+ low-window image base, ASLR flags, Ps1_Ram/Ps1_Heap 16 MB window, and DLL imports."""

from __future__ import annotations

import argparse
import pathlib
import re
import struct
import subprocess
import sys

PS1_RAM_SIZE = 0x200000
PS1_HEAP_SIZE = 0x200000
WINDOW_MASK = ~0xFFFFFF
MAX_LOW_ADDR = 0x80000000

IMAGE_DLLCHARACTERISTICS_HIGH_ENTROPY_VA = 0x0020
IMAGE_DLLCHARACTERISTICS_DYNAMIC_BASE = 0x0040

ALLOWED_WIN_DLL_PREFIXES = (
    "api-ms-win-",
    "ext-ms-win-",
)
ALLOWED_WIN_DLLS = {
    "advapi32.dll",
    "bcrypt.dll",
    "bcryptprimitives.dll",
    "cfgmgr32.dll",
    "comctl32.dll",
    "comdlg32.dll",
    "crypt32.dll",
    "d3d11.dll",
    "d3d12.dll",
    "d3d9.dll",
    "d3dcompiler_47.dll",
    "dbghelp.dll",
    "dwmapi.dll",
    "dxgi.dll",
    "gdi32.dll",
    "hid.dll",
    "imm32.dll",
    "iphlpapi.dll",
    "kernel32.dll",
    "kernelbase.dll",
    "msimg32.dll",
    "msvcrt.dll",
    "ntdll.dll",
    "ole32.dll",
    "oleaut32.dll",
    "opengl32.dll",
    "powrprof.dll",
    "propsys.dll",
    "rpcrt4.dll",
    "sechost.dll",
    "setupapi.dll",
    "shcore.dll",
    "shell32.dll",
    "shlwapi.dll",
    "synchronization.dll",
    "ucrtbase.dll",
    "user32.dll",
    "userenv.dll",
    "uxtheme.dll",
    "version.dll",
    "vulkan-1.dll",
    "winhttp.dll",
    "winmm.dll",
    "winspool.drv",
    "ws2_32.dll",
    "xinput1_4.dll",
}


def parse_pe_header(exe_path: pathlib.Path) -> tuple[int, int]:
    data = exe_path.read_bytes()
    if len(data) < 0x40 or data[:2] != b"MZ":
        raise ValueError(f"{exe_path}: not a valid MZ/PE executable")
    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    if pe_off + 24 > len(data) or data[pe_off : pe_off + 4] != b"PE\x00\x00":
        raise ValueError(f"{exe_path}: missing PE signature at 0x{pe_off:X}")
    opt_size = struct.unpack_from("<H", data, pe_off + 20)[0]
    opt_off = pe_off + 24
    if opt_off + opt_size > len(data) or opt_size < 0x48:
        raise ValueError(f"{exe_path}: truncated PE optional header")
    magic = struct.unpack_from("<H", data, opt_off)[0]
    if magic != 0x20B:
        raise ValueError(f"{exe_path}: expected PE32+ (0x20B), got 0x{magic:X}")
    image_base = struct.unpack_from("<Q", data, opt_off + 24)[0]
    dll_chars = struct.unpack_from("<H", data, opt_off + 70)[0]
    return image_base, dll_chars


def parse_map_symbols(map_path: pathlib.Path, image_base: int) -> dict[str, int]:
    addrs: dict[str, int] = {}
    line_re = re.compile(r"^\s*([0-9A-Fa-f]{8,16})\s+[0-9A-Fa-f]+\s+\d+\s+(Ps1_Ram|Ps1_Heap)\s*$")
    for line in map_path.read_text(encoding="utf-8", errors="ignore").splitlines():
        m = line_re.match(line)
        if m:
            rva_or_va = int(m.group(1), 16)
            sym = m.group(2)
            # lld -Map emits RVAs relative to ImageBase.
            va = rva_or_va if rva_or_va >= image_base else image_base + rva_or_va
            addrs.setdefault(sym, va)
    return addrs


def parse_nm_symbols(exe_path: pathlib.Path, nm_bin: str) -> dict[str, int]:
    out = subprocess.check_output([nm_bin, str(exe_path)], text=True)
    addrs: dict[str, int] = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] in ("Ps1_Ram", "Ps1_Heap"):
            addrs[parts[2]] = int(parts[0], 16)
    return addrs


def check_dlls(exe_path: pathlib.Path, objdump_bin: str) -> list[str]:
    out = subprocess.check_output([objdump_bin, "-p", str(exe_path)], text=True, errors="ignore")
    dlls = re.findall(r"^\s*DLL Name:\s*(\S+)\s*$", out, flags=re.MULTILINE)
    bad: list[str] = []
    for dll in sorted(set(dlls), key=str.lower):
        low = dll.lower()
        if low in ALLOWED_WIN_DLLS or low.startswith(ALLOWED_WIN_DLL_PREFIXES):
            continue
        bad.append(dll)
    return bad


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--exe", required=True, type=pathlib.Path)
    ap.add_argument("--map", type=pathlib.Path, default=None)
    ap.add_argument("--nm", default=None)
    ap.add_argument("--objdump", default="llvm-objdump")
    ap.add_argument("--check-dlls", action="store_true")
    args = ap.parse_args()

    errors: list[str] = []
    image_base, dll_chars = parse_pe_header(args.exe)
    print(f"PE: ImageBase=0x{image_base:08X} DllCharacteristics=0x{dll_chars:04X}")

    if image_base >= MAX_LOW_ADDR:
        errors.append(f"ImageBase 0x{image_base:X} must be < 0x{MAX_LOW_ADDR:X}")
    if dll_chars & IMAGE_DLLCHARACTERISTICS_DYNAMIC_BASE:
        errors.append("DYNAMIC_BASE (ASLR) flag is set; link with --disable-dynamicbase")
    if dll_chars & IMAGE_DLLCHARACTERISTICS_HIGH_ENTROPY_VA:
        errors.append("HIGH_ENTROPY_VA flag is set; link with --disable-high-entropy-va")

    syms: dict[str, int] = {}
    if args.map and args.map.is_file():
        syms = parse_map_symbols(args.map, image_base)
    elif args.nm:
        syms = parse_nm_symbols(args.exe, args.nm)

    if "Ps1_Ram" in syms and "Ps1_Heap" in syms:
        ram = syms["Ps1_Ram"]
        heap = syms["Ps1_Heap"]
        heap_end = heap + PS1_HEAP_SIZE
        print(f"Arena: Ps1_Ram=0x{ram:08X} Ps1_Heap=0x{heap:08X} heap_end=0x{heap_end:08X}")
        if ram >= MAX_LOW_ADDR or heap_end > MAX_LOW_ADDR:
            errors.append(
                f"PS1 arena exceeds 2 GB low window (Ps1_Ram=0x{ram:X}, heap_end=0x{heap_end:X})"
            )
        ram_win = ram & WINDOW_MASK
        end_win = (heap_end - 1) & WINDOW_MASK
        if ram_win != end_win:
            next_win = ram_win + 0x1000000
            pad_needed = next_win - ram
            suggested_base = image_base + (next_win - ram)
            errors.append(
                f"PS1 arena straddles 16 MB boundary (0x{ram_win:X} vs 0x{end_win:X}). "
                f"Fix with -DAC_WIN_ARENA_PAD=0x{pad_needed:X} or -DAC_WIN_IMAGE_BASE=0x{suggested_base:X}"
            )
    elif args.map or args.nm:
        errors.append("Could not locate both Ps1_Ram and Ps1_Heap symbols")

    if args.check_dlls:
        bad_dlls = check_dlls(args.exe, args.objdump)
        if bad_dlls:
            errors.append(f"Unexpected non-system DLL imports: {', '.join(bad_dlls)}")
        else:
            print("DLL check: OK (standard Windows system DLLs only)")

    if errors:
        for e in errors:
            print(f"ERROR: {e}", file=sys.stderr)
        return 1
    print("check_pe_layout: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
