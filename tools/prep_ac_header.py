#!/usr/bin/env python3
"""Transform a decomp overlay header (e.g. fdat201.h) for AC_NATIVE 64-bit __ptr32 builds."""

from __future__ import annotations

import argparse
import pathlib
import re

PSYQ_FUNCS = {
    "strcat", "strcpy", "strcmp", "strlen", "memcpy", "memset", "printf", "sprintf", "abs", "rand", "exit", "open",
    "CompMatrix", "MulMatrix0", "MulMatrix", "MulMatrix2", "MulRotMatrix", "ScaleMatrix", "TransMatrix",
    "SetGeomOffset", "SetGeomScreen", "SetLightMatrix", "SetRotMatrix", "SetTransMatrix", "SetFarColor", "SetFogNearFar",
    "SetBackColor", "RotMatrix", "RotMatrixYXZ", "RotTrans", "RotTransPers", "ApplyMatrix", "ApplyMatrixLV", "ApplyMatrixSV", "PushMatrix", "PopMatrix",
    "Square0", "LoadAverageCol", "LoadAverageShort12",
    "InitGeom", "rsin", "rcos", "ratan2", "SquareRoot0", "VectorNormalSS",
    "ClearImage", "ClearImage2", "ClearOTagR", "DrawOTag", "DrawPrim", "DrawSync", "FntFlush",
    "LoadImage", "MoveImage", "StoreImage", "PutDispEnv", "PutDrawEnv", "SetDefDispEnv", "SetDefDrawEnv",
    "SetDispMask", "ResetGraph", "SetGraphDebug", "OpenTIM", "ReadTIM", "AddPrim", "SetPolyF4", "SetDrawMove", "SetDrawMode",
    "CdControl", "CdControlB", "CdControlF", "CdInit", "CdMix", "CdRead", "CdRead2", "CdReadSync",
    "CdSearchFile", "CdSync", "CdSyncCallback", "CdReadyCallback", "CdPosToInt", "CdIntToPos", "CdLastCom", "CdSetDebug",
    "StCdInterrupt", "StFreeRing", "StGetBackloc", "StGetNext", "StSetRing", "StSetStream", "StUnSetRing",
    "DMACallback", "DeliverEvent", "EnableEvent", "DisableEvent", "CloseEvent", "OpenEvent", "TestEvent", "WaitEvent",
    "EnterCriticalSection", "ExitCriticalSection", "FlushCache", "GetRCnt", "SetRCnt", "StartRCnt",
    "InitHeap2", "malloc2", "free2", "ResetCallback", "VSync",
    "InitPAD", "StartPAD", "ChangeClearPAD", "InitCARD", "StartCARD", "StopCARD", "_bu_init", "_card_clear",
    "SsInit", "SsStart", "SsStart2", "SsEnd", "SsSetTickMode", "SsSetTableSize", "SsSetMVol", "SsSetRVol",
    "SsSetSerialAttr", "SsSetSerialVol", "SsSeqOpen", "SsSeqClose", "SsSeqPlay", "SsSeqStop", "SsSeqSetVol",
    "SsUtAllKeyOff", "SsUtKeyOn", "SsUtKeyOnV", "SsUtKeyOffV", "SsUtSetVVol", "SsUtChangePitch",
    "SsUtSetReverbDepth", "SsUtSetReverbType", "SsUtSetReverbDelay", "SsUtSetReverbFeedback",
    "SsVabClose", "SsVabOpenHead", "SsVabTransBody", "SsVabTransBodyPartly", "SsVabTransCompleted",
    "SpuGetAllKeysStatus",
}

SKIP_TYPEDEFS = {"RECT", "MATRIX", "VECTOR", "SVECTOR", "CVECTOR", "DRAWENV", "DISPENV", "DR_ENV", "DR_MODE", "DR_MOVE", "POLY_F4"}


def add_ptr32_to_decl(line: str) -> str:
    """Insert __ptr32 on pointer declarators in struct fields or extern D_80xxxxxx lines."""
    # Function pointer: ret (*name)(args) or ret (*name[N])(args)
    if re.search(r"\(\s*\*\s*(?:volatile\s+)?[A-Za-z_]", line) and "__ptr32" not in line:
        line = re.sub(r"\(\s*\*\s*", "(* __ptr32 ", line, count=1)
        # Nested pointer inside double-fn-ptr not expected; return early.
        return line

    # Handle double pointers first: T **name -> T * __ptr32 * __ptr32 name
    if "**" in line and "__ptr32" not in line:
        return re.sub(r"\*\s*\*", "* __ptr32 * __ptr32 ", line, count=1)

    # Single pointer: T * [volatile ] name
    if "*" in line and "__ptr32" not in line:
        # Preserve volatile placement: `u8 *volatile D_80...` -> `u8 * __ptr32 volatile D_80...`
        return re.sub(r"\*(\s*(?:volatile\s+|const\s+)?[A-Za-z_])", r"* __ptr32 \1", line, count=1)
    return line


def transform(src_text: str) -> str:
    lines = src_text.splitlines()
    out: list[str] = []
    in_struct = False
    in_skip_typedef = False
    brace_depth = 0
    inserted_native_hdr = False

    for line in lines:
        stripped = line.strip()

        # Insert AC_NATIVE std headers right after `#include "common.h"`
        if not inserted_native_hdr and stripped == '#include "common.h"':
            out.append(line)
            out.append("")
            out.append("#ifdef AC_NATIVE")
            out.append("#include <stdio.h>")
            out.append("#include <stdlib.h>")
            out.append("#include <string.h>")
            out.append("int psyq_open(const char *path, int flags);")
            out.append("#define open psyq_open")
            out.append("#define D_8004A260_a (&D_8004A260)")
            out.append("#endif")
            inserted_native_hdr = True
            continue

        # Track typedef struct blocks to skip PsyQ duplicates or annotate fields
        if not in_struct and not in_skip_typedef:
            if stripped.startswith("typedef struct"):
                # Check single-line typedef
                if "{" in stripped and "}" in stripped:
                    tm = re.search(r"\}\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", stripped)
                    if tm and tm.group(1) in SKIP_TYPEDEFS:
                        out.append("#ifndef AC_NATIVE")
                        out.append(line)
                        out.append("#endif")
                    else:
                        out.append(add_ptr32_to_decl(line))
                    continue
                if "{" in stripped:
                    in_struct = True
                    brace_depth = stripped.count("{") - stripped.count("}")
                    out.append(line)
                    continue

        if in_struct:
            brace_depth += line.count("{") - line.count("}")
            if brace_depth <= 0:
                in_struct = False
                brace_depth = 0
                out.append(line)
                continue
            # Annotate struct fields containing '*'
            if "*" in line and not stripped.startswith("/*") and not stripped.startswith("*"):
                # Avoid modifying inline comments containing '*'
                code_part, sep, comment_part = line.partition("/*")
                if "*" in code_part:
                    line = add_ptr32_to_decl(code_part) + (sep + comment_part if sep else "")
            out.append(line)
            continue

        # Wrap duplicate PsyQ/libc prototypes in #ifndef AC_NATIVE
        pm = re.match(r"^(?:extern\s+)?(?:[A-Za-z_][A-Za-z0-9_]*\s+)+[\*\s]*([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*;", stripped)
        if pm and pm.group(1) in PSYQ_FUNCS:
            out.append("#ifndef AC_NATIVE")
            out.append(line)
            out.append("#endif")
            continue

        # Annotate extern D_80xxxxxx pointer globals (excluding plain non-pointer globals)
        if stripped.startswith("extern ") and "D_80" in stripped and "*" in stripped:
            code_part, sep, comment_part = line.partition("/*")
            if "*" in code_part:
                line = add_ptr32_to_decl(code_part) + (sep + comment_part if sep else "")
            out.append(line)
            continue

        # Wrap SetGeomScreen if prototype didn't match due to weird spacing
        out.append(line)

    # Second pass: wrap multi-line typedef struct blocks whose name is in SKIP_TYPEDEFS
    # (Quick check: fdat201.h may define RECT/MATRIX/etc. as multi-line structs.)
    final_lines: list[str] = []
    i = 0
    while i < len(out):
        s = out[i].strip()
        if s.startswith("typedef struct") and "{" in s and "}" not in s:
            block = [out[i]]
            depth = out[i].count("{") - out[i].count("}")
            j = i + 1
            while j < len(out) and depth > 0:
                block.append(out[j])
                depth += out[j].count("{") - out[j].count("}")
                j += 1
            end_name = ""
            if block:
                em = re.search(r"\}\s*([A-Za-z_][A-Za-z0-9_]*)\s*;", block[-1])
                if em:
                    end_name = em.group(1)
            if end_name in SKIP_TYPEDEFS:
                final_lines.append("#ifndef AC_NATIVE")
                final_lines.extend(block)
                final_lines.append("#endif")
            else:
                final_lines.extend(block)
            i = j
            continue
        final_lines.append(out[i])
        i += 1

    return "\n".join(final_lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--in", dest="inp", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    src = pathlib.Path(args.inp).read_text(encoding="utf-8")
    dst = transform(src)
    out_path = pathlib.Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(dst, encoding="utf-8")
    print(f"Prepared {out_path} ({len(dst.splitlines())} lines)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
