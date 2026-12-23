#!/usr/bin/env python3
"""Port single-player AC1 mission overlays (fdat002..fdat120) for AC_NATIVE 64-bit builds.

Reuses tools/prep_ac_header.py and tools/gen_ovl_relocs.py, emits per-overlay
fdatNNN_rename.h headers, and applies audited 64-bit fixes to fdatNNN.h and fdatNNN.c.
"""

from __future__ import annotations

import argparse
import pathlib
import re
import subprocess
import sys

SCRIPT_DIR = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(SCRIPT_DIR))
import prep_ac_header  # noqa: E402

MISSION_OVERLAYS = [
    "fdat002", "fdat004", "fdat006", "fdat008", "fdat010", "fdat012",
    "fdat014", "fdat016", "fdat018", "fdat020", "fdat022", "fdat024",
    "fdat026", "fdat028", "fdat030", "fdat034", "fdat036", "fdat038",
    "fdat040", "fdat042", "fdat044", "fdat046", "fdat048", "fdat050",
    "fdat052", "fdat054", "fdat056", "fdat060", "fdat062", "fdat064",
    "fdat066", "fdat068", "fdat070", "fdat072", "fdat074", "fdat076",
    "fdat080", "fdat082", "fdat084", "fdat086", "fdat088", "fdat090",
    "fdat092", "fdat094", "fdat096", "fdat098", "fdat120",
]

# Splat mislabeled these fdat202 function addresses as data symbols in mission headers.
D_AS_FUNC_SYMS = (
    "D_80076014",
    "D_80076078",
    "D_800760DC",
    "D_8007618C",
    "D_800763F4",
    "D_800764C4",
)

# Per-overlay addresses for gMsnTurretShot from configs/USA/c_syms.fdatNNN.txt.
TURRET_SHOT_ADDRS = {
    "fdat018": "D_801C80FC",
    "fdat038": "D_801C64D8",
    "fdat040": "D_801CCB30",
    "fdat084": "D_801C7950",
    "fdat098": "D_801CDDE8",
}

OFFER_CB_TYPES = (
    "MsnMsgSrc",
    "Elem801C5C6C",
    "Elem801C6EB0",
    "Sub801C5D80",
    "Elem801C6164",
)

FUNC_801C_RE = re.compile(r"\bfunc_801C[0-9A-Fa-f]{4}\b")
FUNC_801C_DEF_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_\s\*]*?\b(func_801C[0-9A-Fa-f]{4})\s*\(", re.M)
OFFER_CB_RE = re.compile(r"\b(" + "|".join(OFFER_CB_TYPES) + r")\s+\*\*arg2\b")
SHOT_CB_RE = re.compile(
    r"(void\s+func_801C[0-9A-Fa-f]{4}\((?:MsnActor|MsnBot)\s+\*arg0,\s*MsnShot\s+\*arg1,\s*)s32 arg2,\s*s32 arg3(,\s*s32 arg4\))"
)
D_AS_FUNC_DECL_RE = re.compile(
    r"^(?:extern\s+u8\s+|void\s+)(" + "|".join(D_AS_FUNC_SYMS) + r")(?:\[\]|\(\));"
)
RAW_ARG_ADDR_RE = re.compile(r"&arg\d\b(?!->|\.)")
RAW_DOUBLE_PTR_RE = re.compile(r"\*\*")


def patch_header(text: str, needs_72120: bool = False, uptr_arg0_funcs: set[str] | None = None) -> str:
    text = prep_ac_header.transform(text)
    out: list[str] = []
    uptr_arg0_funcs = uptr_arg0_funcs or set()

    for line in text.splitlines():
        stripped = line.strip()

        dm = D_AS_FUNC_DECL_RE.match(stripped)
        if dm:
            sym = dm.group(1)
            fn = "func_" + sym[2:]
            out.append("#ifdef AC_NATIVE")
            out.append(f"void {fn}();")
            out.append(f"#define {sym} {fn}")
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        if stripped.startswith("void func_80012794(") and "s32 arg3" in stripped:
            out.append(line.replace("s32 arg3", "uptr arg3", 1))
            continue

        if stripped.startswith("void func_8004CC30(") and "s32 arg1" in stripped:
            out.append(line.replace("s32 arg1", "uptr arg1", 1))
            continue

        if stripped.startswith("void func_80075350(") and "s32 arg1, s32 arg2, s32 arg3" in stripped:
            out.append(line.replace("s32 arg1, s32 arg2, s32 arg3", "uptr arg1, uptr arg2, uptr arg3", 1))
            continue

        if stripped.startswith("s32 func_80075798(") and "s32 arg2, s32 arg3" in stripped:
            out.append(line.replace("s32 arg2, s32 arg3", "uptr arg2, uptr arg3", 1))
            continue

        if re.match(r"^void func_80075(?:9A4|A18|A54)\(s32 arg0,", stripped):
            out.append(line.replace("s32 arg0,", "uptr arg0,", 1))
            continue

        if stripped.startswith("void func_80078250(") and "s32 arg7" in stripped:
            out.append(line.replace("s32 arg7", "u8 *arg7", 1))
            continue

        if stripped.startswith("s32 func_80074800("):
            ret_line = re.sub(r"^(\s*)s32(\s+func_80074800\()", r"\1void *\2", line, count=1)
            out.append("#ifdef AC_NATIVE")
            out.append(ret_line)
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        if stripped.startswith("s32 func_80071DC4("):
            ret_line = re.sub(r"^(\s*)s32(\s+func_80071DC4\()", r"\1void *\2", line, count=1)
            out.append("#ifdef AC_NATIVE")
            out.append(ret_line)
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        if stripped == "void func_80015258();":
            out.append("#ifdef AC_NATIVE")
            out.append("s32 func_80015258(void *arg0, void *arg1, s32 arg2, void *arg3, void *arg4, void *arg5, void *arg6, s32 n);")
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        if stripped.startswith("void func_80075FC0("):
            out.append(re.sub(r"^(\s*)void(\s+func_80075FC0\()", r"\1s32\2", line, count=1))
            continue

        if stripped.startswith("void func_80077B78("):
            out.append("#ifdef AC_NATIVE")
            out.append("void func_80077B78(void *a, s32 arg1, s32 arg2, s32 arg3, void *s, s32 n, ...);")
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        if stripped == "s32 func_800745D0();":
            out.append("#ifdef AC_NATIVE")
            out.append("s32 func_800745D0(void *arg0, void *arg1, s32 arg2, s32 arg3, s32 arg4, ...);")
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        if stripped.startswith("void func_8008C2FC("):
            out.append("#ifdef AC_NATIVE")
            out.append("void func_8008C2FC(s32 flags, ...);")
            out.append("#else")
            out.append(line)
            out.append("#endif")
            continue

        line = OFFER_CB_RE.sub(r"\1 * __ptr32 *arg2", line)
        line = SHOT_CB_RE.sub(r"\1uptr arg2, uptr arg3\2", line)
        for fn in uptr_arg0_funcs:
            if f"{fn}(s32 arg0" in line:
                line = line.replace(f"{fn}(s32 arg0", f"{fn}(uptr arg0", 1)
        out.append(line)

    if needs_72120 and not re.search(r"\bfunc_80072120\s*\(", text):
        out.extend([
            "",
            "#ifdef AC_NATIVE",
            "void *func_80072120(s32 size);",
            "#endif",
        ])

    return "\n".join(out) + "\n"


def _strip_comments(line: str) -> str:
    line = re.sub(r"/\*.*?\*/", "", line)
    line = re.sub(r"//.*$", "", line)
    return line


def patch_source(name: str, text: str) -> str:
    uses_va = False
    out: list[str] = []

    for line in text.splitlines():
        stripped = line.strip()

        # Remove matching jump-table padding macro lines.
        if stripped == "JTBL_PAD();":
            continue

        indent = line[: len(line) - len(line.lstrip())]

        if stripped == "arg0->unk48 = ((MsnActor **)&arg1)[1];":
            uses_va = True
            out.extend([
                "#ifdef AC_NATIVE",
                f"{indent}{{",
                f"{indent}    va_list ap;",
                f"{indent}    va_start(ap, arg1);",
                f"{indent}    arg0->unk48 = va_arg(ap, MsnActor *);",
                f"{indent}    va_end(ap);",
                f"{indent}}}",
                "#else",
                line,
                "#endif",
            ])
            continue

        if stripped == "arg2 = ((MsnVec **)&arg1)[1];":
            uses_va = True
            out.extend([
                "#ifdef AC_NATIVE",
                f"{indent}{{",
                f"{indent}    va_list ap;",
                f"{indent}    va_start(ap, arg1);",
                f"{indent}    arg2 = va_arg(ap, MsnVec *);",
                f"{indent}    va_end(ap);",
                f"{indent}}}",
                "#else",
                line,
                "#endif",
            ])
            continue

        if stripped == "b = ((MsnVec **)&arg1)[1];":
            uses_va = True
            out.extend([
                "#ifdef AC_NATIVE",
                f"{indent}{{",
                f"{indent}    va_list ap;",
                f"{indent}    va_start(ap, arg1);",
                f"{indent}    b = va_arg(ap, MsnVec *);",
                f"{indent}    va_end(ap);",
                f"{indent}}}",
                "#else",
                line,
                "#endif",
            ])
            continue

        if stripped == "d -= ((u16 **)&arg2)[1][1];":
            uses_va = True
            out.extend([
                "#ifdef AC_NATIVE",
                f"{indent}{{",
                f"{indent}    va_list ap;",
                f"{indent}    va_start(ap, arg2);",
                f"{indent}    d -= va_arg(ap, u16 *)[1];",
                f"{indent}    va_end(ap);",
                f"{indent}}}",
                "#else",
                line,
                "#endif",
            ])
            continue

        if stripped == "func_80075350(&gMsnActors[*(u8 *)&arg0->unk2C->unk10], ((s32 *)&arg2)[1], ((s32 *)&arg2)[2], ((s32 *)&arg2)[3]);":
            uses_va = True
            out.extend([
                "#ifdef AC_NATIVE",
                f"{indent}{{",
                f"{indent}    va_list ap;",
                f"{indent}    uptr a1, a2, a3;",
                f"{indent}    va_start(ap, arg2);",
                f"{indent}    a1 = va_arg(ap, uptr);",
                f"{indent}    a2 = va_arg(ap, uptr);",
                f"{indent}    a3 = va_arg(ap, uptr);",
                f"{indent}    va_end(ap);",
                f"{indent}    func_80075350(&gMsnActors[*(u8 *)&arg0->unk2C->unk10], a1, a2, a3);",
                f"{indent}}}",
                "#else",
                line,
                "#endif",
            ])
            continue

        line = OFFER_CB_RE.sub(r"\1 * __ptr32 *arg2", line)
        line = line.replace("(*(u8 **)D_801A5DC0)", "(*(u8 * __ptr32 *)D_801A5DC0)")
        line = line.replace("**(u16 **)arg0->unk28", "**(u16 * __ptr32 *)arg0->unk28")
        line = SHOT_CB_RE.sub(r"\1uptr arg2, uptr arg3\2", line)
        line = re.sub(r"(func_80078250\([^;]*?,\s*)0(\s*\))", r"\1NULL\2", line)
        out.append(line)

    if uses_va:
        with_stdarg: list[str] = []
        inserted = False
        for line in out:
            with_stdarg.append(line)
            if not inserted and line.strip() == '#include "common.h"':
                with_stdarg.extend([
                    "#ifdef AC_NATIVE",
                    "#include <stdarg.h>",
                    "#endif",
                ])
                inserted = True
        out = with_stdarg

    # Promote func_801Cxxxx(s32 arg0, ...) to uptr arg0 when arg0 is used as a pointer.
    result_text = "\n".join(out)
    uptr_arg0_funcs: set[str] = set()
    for m in re.finditer(
        r"^(?:void|s32)\s+(func_801C[0-9A-Fa-f]{4})\(s32 arg0(,[^)]*)?\)\s*\{(.*?)\n\}",
        result_text,
        re.M | re.S,
    ):
        fn, body = m.group(1), m.group(3)
        if re.search(r"\([A-Za-z_][A-Za-z0-9_]*\s*\*\)arg0\b", body) or re.search(
            r"func_80075(?:9A4|A18|A54)\(arg0,", body
        ):
            uptr_arg0_funcs.add(fn)
    if uptr_arg0_funcs:
        for fn in uptr_arg0_funcs:
            result_text = re.sub(
                rf"\b({fn})\(s32 arg0\b",
                r"\1(uptr arg0",
                result_text,
            )
            result_text = re.sub(
                rf"\b({fn})\(\(s32\)arg0\b",
                r"\1((uptr)arg0",
                result_text,
            )
        result_text = re.sub(
            r"\b(func_80075(?:9A4|A18|A54))\(\(s32\)arg0\b",
            r"\1((uptr)arg0",
            result_text,
        )
    out = result_text.splitlines()
    result = result_text + "\n"

    # Verify zero remaining matching hacks, raw stack varargs, or unannotated double pointers.
    in_else = False
    in_block_comment = False
    for idx, raw_line in enumerate(out, 1):
        s = raw_line.strip()
        if s == "#else":
            in_else = True
            continue
        if s == "#endif":
            in_else = False
            continue
        if in_else:
            continue
        if "/*" in raw_line and "*/" not in raw_line:
            in_block_comment = True
            continue
        if in_block_comment:
            if "*/" in raw_line:
                in_block_comment = False
            continue
        code = _strip_comments(raw_line)
        if "JTBL_PAD" in code:
            raise RuntimeError(f"{name}:{idx}: JTBL_PAD remaining: {raw_line}")
        if RAW_ARG_ADDR_RE.search(code):
            raise RuntimeError(f"{name}:{idx}: raw &arg stack-index remaining: {raw_line}")
        if RAW_DOUBLE_PTR_RE.search(code.replace("**(u16 * __ptr32 *)", "*(*(u16 * __ptr32 *))")):
            raise RuntimeError(f"{name}:{idx}: raw ** remaining: {raw_line}")

    return result, uptr_arg0_funcs


def write_rename_header(name: str, src_text: str, reloc_text: str, out_path: pathlib.Path) -> int:
    prefix = "f" + name[4:]
    guard = name.upper() + "_RENAME_H"
    syms = set(FUNC_801C_DEF_RE.findall(src_text))
    syms.update(FUNC_801C_RE.findall(reloc_text))

    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        f"/* Prefix {name.upper()} mission functions so they do not collide with other mission overlays. */",
    ]
    for sym in sorted(syms):
        lines.append(f"#define {sym} {prefix}_{sym}")

    if name in TURRET_SHOT_ADDRS:
        addr = TURRET_SHOT_ADDRS[name]
        lines.append("")
        lines.append(f"/* Per-overlay gMsnTurretShot address from configs/USA/c_syms.{name}.txt. */")
        lines.append(f"#define gMsnTurretShot {addr}")

    lines.extend(["", f"#endif /* {guard} */", ""])
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines), encoding="utf-8")
    return len(syms)


def port_overlay(name: str, decomp_dir: pathlib.Path, pc_dir: pathlib.Path) -> None:
    func_name = "Ac1_RelocateFdat" + name[4:]
    asm_dir = decomp_dir / "asm" / "USA" / name
    src_in = decomp_dir / "src" / name / f"{name}.c"
    hdr_in = decomp_dir / "include" / f"{name}.h"

    hdr_out = pc_dir / "games" / "ac1" / "include" / f"{name}.h"
    rename_out = pc_dir / "games" / "ac1" / "include" / f"{name}_rename.h"
    src_out = pc_dir / "games" / "ac1" / "src" / name / f"{name}.c"
    reloc_out = pc_dir / "games" / "ac1" / "src" / name / f"{name}_relocs.c"

    src_text, uptr_arg0_funcs = patch_source(name, src_in.read_text(encoding="utf-8"))
    src_out.parent.mkdir(parents=True, exist_ok=True)
    src_out.write_text(src_text, encoding="utf-8")

    needs_72120 = "func_80072120(" in src_text
    hdr_text = patch_header(hdr_in.read_text(encoding="utf-8"), needs_72120, uptr_arg0_funcs)
    hdr_out.parent.mkdir(parents=True, exist_ok=True)
    hdr_out.write_text(hdr_text, encoding="utf-8")

    proc = subprocess.run(
        [
            sys.executable,
            str(SCRIPT_DIR / "gen_ovl_relocs.py"),
            "--asm-dir", str(asm_dir),
            "--func-name", func_name,
            "--out", str(reloc_out),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    if "unresolved=0" not in proc.stdout:
        raise RuntimeError(f"{name}: unresolved relocations: {proc.stdout.strip()}")

    reloc_text = reloc_out.read_text(encoding="utf-8")
    nsyms = write_rename_header(name, src_text, reloc_text, rename_out)
    print(f"{name}: renamed={nsyms} | {proc.stdout.strip()}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--decomp-dir", required=True, help="Path to nin9ball-Armored-Core-Decomp")
    ap.add_argument("--pc-dir", required=True, help="Path to armored-core-pc")
    ap.add_argument("--overlays", nargs="*", help="Subset of overlays (default: all 47)")
    args = ap.parse_args()

    decomp_dir = pathlib.Path(args.decomp_dir)
    pc_dir = pathlib.Path(args.pc_dir)
    ovls = args.overlays if args.overlays else MISSION_OVERLAYS

    for name in ovls:
        port_overlay(name, decomp_dir, pc_dir)

    print(f"Ported {len(ovls)} mission overlay(s).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
