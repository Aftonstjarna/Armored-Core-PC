#!/usr/bin/env python3
"""Build-time AC_PIE source/header transformer for ARM64 & >4 GB PIE/ASLR compatibility.

Rewrites:
  1. 32-bit function-pointer fields/expressions (`ret (* __ptr32)(args)`) into
     4-byte `AcFn32` handle-table entries (`psyq/ac_fn_tbl.h`).
  2. 32-bit data-pointer fields/expressions (`T * __ptr32`) into 4-byte `AcPtr32`
     base-plus-offset virtual pointers (`psyq/ps1mem.h`).
  3. 32-bit integer <-> pointer casts (`(s32)ptr`, `(u32)ptr`, `(T *)int32`) into
     `Ps1_PtrTo32` / `Ps1_PtrFrom32` / `Ac_FnTo32`.
  4. Injects `#include "ac1_ram_syms.h"` after each source file's top #include block.

After transformation, zero `__ptr32` tokens remain in active AC_PIE C code, allowing
native macOS ARM64 binaries to keep XNU's mandatory 4 GB `__PAGEZERO` and map `Ps1_Ram`
above 4 GB.
"""

from __future__ import annotations

import argparse
import concurrent.futures
import json
import pathlib
import re
import subprocess
from typing import Any

# Matches a single __ptr32 function-pointer inner declarator in Clang's printed type.
FN_PTR32_INNER = r"\(\s*\*\s*(?:(?:__ptr32|__sptr|__uptr|volatile|const)\s+)*__ptr32(?:\s+(?:__ptr32|__sptr|__uptr|volatile|const))*\s*\)"
FN_PTR32_TYPE_RE = re.compile(FN_PTR32_INNER)
NATIVE_FN_PTR_RE = re.compile(r"\(\s*\*\s*\)")

# Qualifiers that may accompany __ptr32 in Clang's printed type strings.
_PTR_QUALS = {"__ptr32", "__sptr", "__uptr", "const", "volatile", "restrict"}


def _clean_ptr32_type_str(qual: str) -> str:
    """Normalize Clang's printed __sptr/__uptr prefixes."""
    return re.sub(r"\b(?:__sptr|__uptr)\s+", "", qual).strip()


def is_fn_ptr32_type(qual: str) -> bool:
    if not qual or "__ptr32" not in qual:
        return False
    m = FN_PTR32_TYPE_RE.search(qual)
    if not m:
        return False
    after = qual[m.end():].lstrip()
    return after.startswith("(")


def is_native_fn_ptr_type(qual: str) -> bool:
    if not qual or "__ptr32" in qual:
        return False
    m = NATIVE_FN_PTR_RE.search(qual)
    if not m:
        return False
    after = qual[m.end():].lstrip()
    return after.startswith("(")


def is_data_ptr32_type(qual: str) -> bool:
    """True if the outermost pointer level of `qual` is a data `__ptr32` pointer."""
    if not qual or "__ptr32" not in qual:
        return False
    if is_fn_ptr32_type(qual):
        return False
    q = _clean_ptr32_type_str(qual)
    if q.endswith("]"):
        return False
    # Split trailing qualifier tokens after the last '*'.
    last_star = q.rfind("*")
    if last_star == -1:
        return False
    tail = q[last_star + 1:].strip()
    if not tail:
        return False
    toks = tail.split()
    return "__ptr32" in toks and all(t in _PTR_QUALS for t in toks)


def to_native_data_type(qual: str) -> str:
    """Convert outer data `__ptr32` type to native 64-bit pointer type (for casts).

    Examples:
      "u8 * __ptr32"                -> "u8 *"
      "struct Foo * __ptr32"        -> "struct Foo *"
      "SVECTOR * __ptr32 * __ptr32" -> "AcPtr32 *"
      "u32 * __ptr32 * __ptr32"     -> "AcPtr32 *"
      "void * __ptr32 volatile"     -> "void *"
    """
    q = _clean_ptr32_type_str(qual)
    last_star = q.rfind("*")
    if last_star == -1:
        return q
    pointee = q[:last_star].strip()
    # If the pointee itself is a data __ptr32 (double __ptr32), its in-memory slot is AcPtr32.
    if is_data_ptr32_type(pointee):
        return "AcPtr32 *"
    if is_fn_ptr32_type(pointee):
        return "AcFn32 *"
    # Also handle Clang printing `const u8 * __ptr32` etc.
    return f"{pointee} *"


def to_native_fn_type(qual: str) -> str:
    """Convert 'ret (* __ptr32)(args)' -> 'ret (*)(args)'."""
    return FN_PTR32_TYPE_RE.sub("(*)", qual, count=1)


def is_int32_type(node: dict[str, Any]) -> bool:
    t = node.get("type")
    if not isinstance(t, dict):
        return False
    q = t.get("qualType", "")
    dq = t.get("desugaredQualType", "")
    ints = ("s32", "u32", "int", "unsigned int", "long", "unsigned long")
    # Note: on LP64, `long` is 64-bit! Only treat true 32-bit types as int32.
    ints32 = ("s32", "u32", "int", "unsigned int", "int32_t", "uint32_t")
    if q in ints32:
        return True
    if dq in ints32 and q not in ("long", "unsigned long", "sptr", "uptr", "intptr_t", "uintptr_t", "size_t", "ptrdiff_t"):
        return True
    return False


def is_exact_int32_qual(q: str, dq: str = "") -> bool:
    ints32 = ("s32", "u32", "int", "unsigned int", "int32_t", "uint32_t")
    if q in ints32:
        return True
    if dq in ints32 and q not in ("long", "unsigned long", "sptr", "uptr", "intptr_t", "uintptr_t", "size_t", "ptrdiff_t"):
        return True
    return False


# ---------------------------------------------------------------------------
# Header transformation
# ---------------------------------------------------------------------------

_HDR_FN_RE = re.compile(
    r"^(\s*(?:extern\s+)?(?:static\s+)?)"
    r"(.+?)\s*\(\s*\*\s*__ptr32\s+((?:volatile\s+|const\s+)?)([A-Za-z_][A-Za-z0-9_]*)"
    r"(\s*\[[^\]]*\])?\s*\)\s*\(([^;]*)\)\s*;\s*$"
)
_HDR_DATA_RE = re.compile(
    r"^(\s*(?:extern\s+)?(?:static\s+)?)"
    r"(?:(?:const|volatile|struct|union)\s+)*[A-Za-z_][A-Za-z0-9_]*(?:\s*\*+\s*(?:__ptr32\s+)?)*\s+"
    r"\*?\s*__ptr32\s+((?:const\s+|volatile\s+)?)([A-Za-z_][A-Za-z0-9_]*)(\s*\[[^\]]*\])*\s*;\s*$"
)
# More explicit regex covering `T * __ptr32 name[N];`, `T * __ptr32 * __ptr32 name[N];`, `volatile T * __ptr32 name;`
_HDR_DATA_EXACT_RE = re.compile(
    r"^(\s*(?:extern\s+)?(?:static\s+)?)"
    r"(?:(?:const|volatile|struct|union)\s+)*[A-Za-z_][A-Za-z0-9_]*"
    r"(?:\s*\*\s*(?:__ptr32\s+)?)+"
    r"((?:const\s+|volatile\s+)?)"
    r"([A-Za-z_][A-Za-z0-9_]*)(\s*\[[^\]]*\])*\s*;\s*$"
)
_INLINE_PARAM_PTR32_RE = re.compile(
    r"\b(?:struct\s+|union\s+|const\s+|volatile\s+)*[A-Za-z_][A-Za-z0-9_]*\s*\*\s*__ptr32\s*(?=\*)"
)


def transform_header_decl_line(line: str) -> str:
    """Transform a header declaration line containing `__ptr32`."""
    code, sep, comment = line.partition("/*")
    if "__ptr32" not in code:
        if line.strip() == "#define PLAYER ((Player80039D18 *)D_80039D18)":
            return "#define PLAYER ((Player80039D18 *)Ps1_PtrUnwrap(D_80039D18))"
        return line
    stripped = code.strip()
    if stripped.startswith("//") or stripped.startswith("*") or stripped.startswith("#"):
        return line
    if "_Static_assert" in code:
        return line

    # Case 1: Function pointer declaration: ret (* __ptr32 [qual] name[N])(args);
    if "(*" in code:
        m = _HDR_FN_RE.match(code)
        if m:
            prefix, _ret, qual, name, arr, _args = m.groups()
            arr = arr or ""
            qual = qual.strip()
            qual_s = f"{qual} " if qual else ""
            return f"{prefix}{qual_s}AcFn32 {name}{arr};{sep}{comment}"
        # Parameter inside a function prototype containing a fn-ptr32? Not expected, fall through.
        return line

    # Case 2: Single-line struct typedef: typedef struct Foo { u8 * __ptr32 prim; } Foo;
    if stripped.startswith("typedef struct") and "{" in code and "}" in code:
        new_code = re.sub(
            r"(?:(?:const|volatile|struct|union)\s+)*[A-Za-z_][A-Za-z0-9_]*\s*\*\s*__ptr32\s+([A-Za-z_][A-Za-z0-9_]*(?:\s*\[[^\]]*\])*)",
            r"AcPtr32 \1",
            code,
        )
        return f"{new_code}{sep}{comment}"

    # Case 3: Function prototype parameter `T * __ptr32 *arg` (including multi-line prototypes)
    if "(" in code and re.search(r"\*\s*__ptr32\s*\*", code):
        new_code = _INLINE_PARAM_PTR32_RE.sub("AcPtr32 ", code)
        return f"{new_code}{sep}{comment}"

    # Case 4: Data pointer field / extern / static: T * __ptr32 [* __ptr32] name[N];
    m = _HDR_DATA_EXACT_RE.match(code)
    if m:
        prefix, qual, name, arr = m.groups()
        # Note: capture ALL trailing array dimensions cleanly.
        m_arr = re.search(r"([A-Za-z_][A-Za-z0-9_]*)((?:\s*\[[^\]]*\])*)\s*;\s*$", code)
        if m_arr:
            name, arr = m_arr.group(1), m_arr.group(2)
        arr = arr or ""
        qual = qual.strip()
        qual_s = f"{qual} " if qual else ""
        return f"{prefix}{qual_s}AcPtr32 {name}{arr};{sep}{comment}"

    return line


def _find_remaining_ptr32(text: str, filename: str) -> list[str]:
    """Return active (non-comment, non-macro, non-#ifndef AC_NATIVE) lines containing `__ptr32`."""
    bad: list[str] = []
    pp_stack: list[tuple[bool, bool]] = []  # (this_branch_inactive, parent_inactive)
    in_block_comment = False
    for lineno, raw_line in enumerate(text.splitlines(), 1):
        # Strip block/line comments minimally for checking.
        line = raw_line
        out_chars: list[str] = []
        i = 0
        n = len(line)
        while i < n:
            if in_block_comment:
                if i + 1 < n and line[i] == "*" and line[i + 1] == "/":
                    in_block_comment = False
                    i += 2
                else:
                    i += 1
            else:
                if i + 1 < n and line[i] == "/" and line[i + 1] == "*":
                    in_block_comment = True
                    i += 2
                elif i + 1 < n and line[i] == "/" and line[i + 1] == "/":
                    break
                else:
                    out_chars.append(line[i])
                    i += 1
        code = "".join(out_chars)
        s = code.strip()
        if s.startswith("#ifndef AC_NATIVE") or s.startswith("#if !defined(AC_NATIVE)"):
            parent_off = (pp_stack[-1][0] or pp_stack[-1][1]) if pp_stack else False
            pp_stack.append((True, parent_off))
            continue
        if s.startswith("#if"):
            parent_off = (pp_stack[-1][0] or pp_stack[-1][1]) if pp_stack else False
            # Also skip #if !defined(AC_PIE) / #ifndef AC_PIE blocks!
            this_off = s.startswith("#ifndef AC_PIE") or s.startswith("#if !defined(AC_PIE)")
            pp_stack.append((this_off, parent_off))
            continue
        if s.startswith("#else") and pp_stack:
            this_off, parent_off = pp_stack[-1]
            pp_stack[-1] = (not this_off, parent_off) if this_off else (False, parent_off)
            continue
        if s.startswith("#endif") and pp_stack:
            pp_stack.pop()
            continue
        if pp_stack and (pp_stack[-1][0] or pp_stack[-1][1]):
            continue
        if s.startswith("#"):
            continue
        if "__ptr32" in code:
            bad.append(f"{filename}:{lineno}: {raw_line.strip()}")
    return bad


def transform_headers(src_inc: pathlib.Path, dst_inc: pathlib.Path) -> None:
    dst_inc.mkdir(parents=True, exist_ok=True)
    leftovers: list[str] = []
    for src in sorted(src_inc.glob("*.h")):
        text = src.read_text(encoding="utf-8")
        out_lines = [transform_header_decl_line(line) for line in text.splitlines()]
        out_text = "\n".join(out_lines) + "\n"
        (dst_inc / src.name).write_text(out_text, encoding="utf-8")
        if src.name != "common.h":
            leftovers.extend(_find_remaining_ptr32(out_text, src.name))
    if leftovers:
        preview = "\n  ".join(leftovers[:20])
        raise RuntimeError(f"Header transform left {len(leftovers)} active __ptr32 lines:\n  {preview}")


# ---------------------------------------------------------------------------
# AST-based source transformer with composable Wrap + Replace edits
# ---------------------------------------------------------------------------

def _norm_file(f: str) -> str:
    return str(pathlib.Path(f).resolve()) if (f.startswith("/") or "/" in f) else f


_SKIP_MACRO_NAMES = frozenset({"addPrim", "setaddr", "getaddr", "setlen", "setcode", "P_AC", "PL_AC", "DIV_QUEUE", "DIV_PALCOL", "DIV_MID", "DIV_MID_FLAT", "va_arg", "gte_lddp"})


def _consume_loc(
    d: Any,
    last_file: list[str],
    target_abs: str = "",
    raw_bytes: bytes = b"",
) -> tuple[str, int, int] | None:
    if not isinstance(d, dict):
        return None
    if "expansionLoc" in d:
        sp = d.get("spellingLoc")
        sp_file = last_file[0]
        sp_info: tuple[str, int, int] | None = None
        if isinstance(sp, dict):
            if "file" in sp:
                last_file[0] = _norm_file(sp["file"])
            sp_file = last_file[0]
            soff, stl = sp.get("offset"), sp.get("tokLen")
            if soff is not None and stl is not None:
                sp_info = (sp_file, int(soff), int(soff) + int(stl))
        ex = d["expansionLoc"]
        ex_info: tuple[str, int, int] | None = None
        is_arg_exp = False
        if isinstance(ex, dict):
            if "file" in ex:
                last_file[0] = _norm_file(ex["file"])
            is_arg_exp = bool(ex.get("isMacroArgExpansion"))
            eoff, etl = ex.get("offset"), ex.get("tokLen")
            if eoff is not None and etl is not None:
                ex_info = (last_file[0], int(eoff), int(eoff) + int(etl))
        if is_arg_exp:
            return sp_info
        if ex_info is not None:
            ef, es, ee = ex_info
            if target_abs and raw_bytes and ef == target_abs:
                tok = raw_bytes[es:ee].decode("utf-8", errors="ignore")
                if tok in _SKIP_MACRO_NAMES:
                    return None
            return ex_info
        return None
    if "file" in d:
        last_file[0] = _norm_file(d["file"])
    off, tl = d.get("offset"), d.get("tokLen")
    if off is not None and tl is not None:
        return (last_file[0], int(off), int(off) + int(tl))
    return None


def propagate_files(
    node: dict[str, Any],
    state: list[str],
    target_abs: str,
    out_map: dict[int, tuple[int, int, str]],
    raw_bytes: bytes = b"",
) -> None:
    if "loc" in node:
        _consume_loc(node["loc"], state, target_abs, raw_bytes)
    rng = node.get("range")
    if isinstance(rng, dict):
        binfo = _consume_loc(rng.get("begin"), state, target_abs, raw_bytes)
        einfo = _consume_loc(rng.get("end"), state, target_abs, raw_bytes)
        if binfo and einfo and binfo[0] == target_abs and einfo[0] == target_abs:
            out_map[id(node)] = (binfo[1], einfo[2], target_abs)
    for k, v in node.items():
        if k in ("loc", "range", "includedFrom"):
            continue
        if isinstance(v, dict):
            propagate_files(v, state, target_abs, out_map, raw_bytes)
        elif isinstance(v, list):
            for ch in v:
                if isinstance(ch, dict):
                    propagate_files(ch, state, target_abs, out_map, raw_bytes)


def get_qual(node: dict[str, Any]) -> str:
    t = node.get("type")
    if isinstance(t, dict):
        return t.get("qualType", "")
    return ""


def get_desugared_qual(node: dict[str, Any]) -> str:
    t = node.get("type")
    if isinstance(t, dict):
        return t.get("desugaredQualType", "")
    return ""


def unwrap_implicit(node: dict[str, Any]) -> dict[str, Any]:
    while node.get("kind") in ("ImplicitCastExpr", "ParenExpr"):
        inner = node.get("inner")
        if not inner:
            break
        node = inner[0]
    return node


def is_null_expr(node: dict[str, Any]) -> bool:
    ck = node.get("castKind", "")
    if ck == "NullToPointer":
        return True
    u = unwrap_implicit(node)
    if u.get("kind") == "IntegerLiteral" and u.get("value") == "0":
        return True
    if u.get("kind") == "CStyleCastExpr":
        inner = u.get("inner", [])
        if inner and is_null_expr(inner[0]):
            return True
    return False


def is_fn_ptr32_lval_rval(node: dict[str, Any]) -> bool:
    if not is_fn_ptr32_type(get_qual(node)):
        return False
    k = node.get("kind", "")
    if k == "ImplicitCastExpr":
        ck = node.get("castKind", "")
        if ck in ("AddressSpaceConversion", "NullToPointer"):
            return False
        if ck == "LValueToRValue":
            return True
        inner = node.get("inner", [])
        return bool(inner and is_fn_ptr32_lval_rval(inner[0]))
    if k in ("MemberExpr", "ArraySubscriptExpr", "DeclRefExpr", "UnaryOperator"):
        return True
    if k == "ParenExpr":
        inner = node.get("inner", [])
        return bool(inner and is_fn_ptr32_lval_rval(inner[0]))
    return False


def is_data_ptr32_lval(node: dict[str, Any]) -> bool:
    """True if `node` is an lvalue expression of data `T * __ptr32` type."""
    if not is_data_ptr32_type(get_qual(node)):
        return False
    k = node.get("kind", "")
    if k in ("MemberExpr", "ArraySubscriptExpr", "DeclRefExpr", "UnaryOperator"):
        return True
    if k == "ParenExpr":
        inner = node.get("inner", [])
        return bool(inner and is_data_ptr32_lval(inner[0]))
    return False


def find_include_insert_offset(src_bytes: bytes) -> int:
    lines = src_bytes.splitlines(keepends=True)
    off = 0
    last_inc_end = 0
    for line in lines:
        s = line.decode("utf-8", errors="ignore").strip()
        if not s or s.startswith("/*") or s.startswith("*") or s.startswith("//"):
            off += len(line)
            continue
        if s.startswith("#include"):
            last_inc_end = off + len(line)
        elif (
            s.startswith("#if")
            or s.startswith("#else")
            or s.startswith("#elif")
            or s.startswith("#endif")
            or s.startswith("#define")
            or s.startswith("#undef")
            or (s.startswith("extern ") and s.endswith(";"))
        ):
            pass
        else:
            break
        off += len(line)
    return last_inc_end


def _apply_composable_edits(
    raw_bytes: bytes,
    replaces: list[tuple[int, int, bytes]],
    wraps: list[tuple[int, int, int, bytes, bytes]],
    inc_off: int,
    inc_snippet: bytes,
) -> bytes:
    """Apply non-overlapping `replaces` and arbitrarily nested `wraps` cleanly.

    Each wrap is `(start, end, order, prefix, suffix)` where smaller `order` is outer.
    At any byte offset `pos`:
      - Suffixes emit BEFORE prefixes (higher `order` first for suffixes; lower `order` first for prefixes).
      - Replaces overwrite `[s, e)` after prefixes at `s` and before suffixes at `e`.
    """
    # Filter replaces to non-overlapping (earliest / shortest-first; skip overlaps).
    replaces.sort(key=lambda r: (r[0], r[1] - r[0]))
    clean_rep: list[tuple[int, int, bytes]] = []
    last_end = -1
    for s, e, txt in replaces:
        if s < last_end:
            continue
        clean_rep.append((s, e, txt))
        last_end = e

    # Deduplicate identical wraps (e.g. macro arguments expanded multiple times in a macro body).
    seen_wraps: set[tuple[int, int, bytes, bytes]] = set()
    suffix_at: dict[int, list[tuple[int, bytes]]] = {}
    prefix_at: dict[int, list[tuple[int, bytes]]] = {}
    for s, e, order, pre, suf in wraps:
        key = (s, e, pre, suf)
        if key in seen_wraps:
            continue
        seen_wraps.add(key)
        if pre:
            prefix_at.setdefault(s, []).append((order, pre))
        if suf:
            suffix_at.setdefault(e, []).append((order, suf))

    rep_starts: dict[int, tuple[int, int, bytes]] = {s: (s, e, txt) for s, e, txt in clean_rep}

    positions = set(suffix_at.keys()) | set(prefix_at.keys()) | set(rep_starts.keys()) | {inc_off, len(raw_bytes)}
    sorted_pos = sorted(positions)

    out: list[bytes] = []
    cur = 0
    inc_done = False

    for pos in sorted_pos:
        if pos < cur:
            continue
        if pos > cur:
            out.append(raw_bytes[cur:pos])
            cur = pos

        # 1. Close suffixes ending at pos (inner first = descending order).
        if pos in suffix_at:
            for _ord, suf in sorted(suffix_at[pos], key=lambda x: -x[0]):
                out.append(suf)

        # 2. Inject #include snippet once at inc_off.
        if not inc_done and pos == inc_off:
            out.append(inc_snippet)
            inc_done = True

        # 3. Open prefixes starting at pos (outer first = ascending order).
        if pos in prefix_at:
            for _ord, pre in sorted(prefix_at[pos], key=lambda x: x[0]):
                out.append(pre)

        # 4. Apply replace starting at pos (advancing cur past original bytes).
        if pos in rep_starts:
            rs, re_pos, txt = rep_starts[pos]
            out.append(txt)
            # Emit any suffixes strictly inside (rs, re_pos) shouldn't exist for leaf replaces.
            cur = re_pos

    if cur < len(raw_bytes):
        out.append(raw_bytes[cur:])
    return b"".join(out)


def _find_type_spelling_replaces(raw_bytes: bytes, excluded_lines: list[tuple[int, int]]) -> list[tuple[int, int, bytes]]:
    """Replace local/param/cast data `__ptr32` type spellings with `AcPtr32` tokens
    WITHOUT disturbing surrounding expressions so AST Wrap edits still compose."""
    replaces: list[tuple[int, int, bytes]] = []
    # Match lines outside excluded fn-ptr32 lines.
    excl_set = set(excluded_lines)
    off = 0
    for line in raw_bytes.splitlines(keepends=True):
        lo, hi = off, off + len(line)
        off = hi
        if (lo, hi) in excl_set:
            continue
        ls = line.decode("utf-8", errors="ignore")
        if "__ptr32" not in ls:
            continue
        # Strip inline comment boundary so we don't rewrite inside comments.
        code_part = ls.partition("/*")[0].partition("//")[0]
        if "__ptr32" not in code_part:
            continue
        stripped = code_part.strip()
        if stripped.startswith("#") or (stripped.startswith("*") and not stripped.startswith("*(")):
            continue
        # Replace `T * __ptr32 * __ptr32` -> `AcPtr32 *` (keep outer * pointer level)
        for m in re.finditer(r"(?:(?:struct|union|const|volatile)\s+)*[A-Za-z_][A-Za-z0-9_]*\s*\*\s*__ptr32\s*\*\s*__ptr32\b", code_part):
            replaces.append((lo + m.start(), lo + m.end(), b"AcPtr32"))
        # Replace `T * __ptr32` when followed by `*` (e.g. casts `(u8 * __ptr32 *)`, params `MsnMsgSrc * __ptr32 *arg2`, locals `Obj * __ptr32 *slots;`)
        for m in re.finditer(r"(?:(?:struct|union|const|volatile)\s+)*[A-Za-z_][A-Za-z0-9_]*\s*\*\s*__ptr32(?=\s*\*)", code_part):
            # Avoid overlapping a double-ptr32 match already emitted at same span.
            ms, me = lo + m.start(), lo + m.end()
            if any(rs <= ms < re_ for rs, re_, _ in replaces):
                continue
            replaces.append((ms, me, b"AcPtr32"))
        # Replace `extern T * __ptr32 name;` -> `extern AcPtr32 name;`
        m_ext = re.match(r"^\s*extern\s+((?:(?:struct|union|const|volatile)\s+)*[A-Za-z_][A-Za-z0-9_]*\s*\*\s*__ptr32)\s+[A-Za-z_]", code_part)
        if m_ext:
            replaces.append((lo + m_ext.start(1), lo + m_ext.end(1), b"AcPtr32"))
    return replaces


_PTR32_BASES = frozenset({"D_8019F51C", "D_8019B484", "D_801AB67C", "a->ops"})


def _unwrap_if_ptr32_base(expr: str) -> str:
    s = expr.strip()
    if s in _PTR32_BASES:
        return f"Ps1_PtrUnwrap({s})"
    return expr


def _rewrite_fn_ptr32_line(ls: str) -> str:
    """Rewrite the ~28 explicit `(* __ptr32 *)` lines in .c files (both fn-ptr32 and co-located data __ptr32)."""
    new_ls = ls
    # fdat201.c:18777: if (*(Obj8004DEB0 * __ptr32 *)sub == &D_801BC4F8) {
    new_ls = new_ls.replace(
        "*(Obj8004DEB0 * __ptr32 *)sub",
        "((Obj8004DEB0 *)Ps1_PtrUnwrap(*(AcPtr32 *)sub))",
    )
    # fdat201.c:18780: (*(Obj8004DEB0 * __ptr32 *)sub)->unk74 = *(void (* __ptr32 *)())(sub + 4);
    new_ls = new_ls.replace(
        "*(void (* __ptr32 *)())(sub + 4)",
        "*(AcFn32 *)(sub + 4)",
    )
    # fdat201.c:21990 / 26918: (*(Obj8004DEB0 * __ptr32 *)m)->unk74 = ((void (* __ptr32 *)())m)[1];
    new_ls = new_ls.replace(
        "*(Obj8004DEB0 * __ptr32 *)m",
        "((Obj8004DEB0 *)Ps1_PtrUnwrap(*(AcPtr32 *)m))",
    )
    new_ls = new_ls.replace(
        "((void (* __ptr32 *)())m)[1]",
        "((AcFn32 *)m)[1]",
    )
    # fdat201.c:37631: *(void (* __ptr32 *)())((u8 *)arg0 + 0x74) = func_800A9AFC;
    new_ls = re.sub(
        r"\*\s*\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*\)\s*\)\s*(\([^;]+?\))\s*=\s*([^;]+);",
        r"*(AcFn32 *)\1 = Ac_FnWrap((const void *)(uintptr_t)(\2));",
        new_ls,
    )
    # fdat202/203/204: ((void (* __ptr32 *)(void))D_8019F51C)[5]();
    new_ls = re.sub(
        r"\(\s*\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*void\s*\)\s*\)\s*([^)]+)\)\s*\[([^\]]+)\]\s*\(\s*\)",
        lambda m: f"((void (*)(void))Ac_FnUnwrap(((AcFn32 *){_unwrap_if_ptr32_base(m.group(1))})[{m.group(2)}]))()",
        new_ls,
    )
    # fdat202/203/204: ((s32 (* __ptr32 *)())D_8019F51C)[2](b)
    new_ls = re.sub(
        r"\(\s*\(\s*(s32|void)\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*\)\s*\)\s*([^)]+)\)\s*\[([^\]]+)\]\s*\(",
        lambda m: f"(({m.group(1)} (*)())Ac_FnUnwrap(((AcFn32 *){_unwrap_if_ptr32_base(m.group(2))})[{m.group(3)}]))(",
        new_ls,
    )
    # fdat202: (*(void (* __ptr32 *)())D_8019F51C)();
    new_ls = re.sub(
        r"\(\s*\*\s*\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*\)\s*\)\s*([^)]+)\)\s*\(",
        lambda m: f"((void (*)())Ac_FnUnwrap(*(AcFn32 *){_unwrap_if_ptr32_base(m.group(1))}))(",
        new_ls,
    )
    # fdat202/203/204: if (a->ops != NULL && ((void (* __ptr32 *)())a->ops)[1] != NULL)
    new_ls = new_ls.replace("a->ops != NULL", "a->ops.v != 0u")
    new_ls = re.sub(
        r"\(\s*\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*\)\s*\)\s*([^)]+)\)\s*\[([^\]]+)\]\s*!=\s*NULL",
        lambda m: f"(((AcFn32 *){_unwrap_if_ptr32_base(m.group(1))})[{m.group(2)}].id != 0u)",
        new_ls,
    )
    # fdat203/204: (*(void (* __ptr32 *)())(a + 0x5C))(a, d, b, c, r);
    new_ls = re.sub(
        r"\(\s*\*\s*\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*\)\s*\)\s*\(([^)]+)\)\s*\)\s*\(",
        r"((void (*)())Ac_FnUnwrap(*(AcFn32 *)(\1)))(",
        new_ls,
    )
    # fdat201/203/204: void (* __ptr32 *p)(void); / void (* __ptr32 *v)();
    new_ls = re.sub(
        r"\bvoid\s*\(\s*\*\s*__ptr32\s*\*\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*\([^)]*\)\s*;",
        r"AcFn32 *\1;",
        new_ls,
    )
    # fdat202: p = (void (* __ptr32 *)(void))D_8019F51C;
    new_ls = re.sub(
        r"\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*void\s*\)\s*\)\s*([A-Za-z_][A-Za-z0-9_]*)",
        lambda m: f"(AcFn32 *){_unwrap_if_ptr32_base(m.group(1))}",
        new_ls,
    )
    new_ls = re.sub(
        r"\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*void\s*\)\s*\)",
        "(AcFn32 *)",
        new_ls,
    )
    # fdat203/204: v = *(void (* __ptr32 * __ptr32 *)())((u8 *)arg1 + 0x14);
    new_ls = re.sub(
        r"\*\s*\(\s*void\s*\(\s*\*\s*__ptr32\s*\*\s*__ptr32\s*\*\s*\)\s*\(\s*\)\s*\)\s*(\([^;]+?\));",
        r"(AcFn32 *)Ps1_PtrUnwrap(*(AcPtr32 *)\1);",
        new_ls,
    )
    return new_ls


def transform_source(
    src_path: pathlib.Path,
    out_path: pathlib.Path,
    clang_bin: str,
    clang_args: list[str],
) -> None:
    target_abs = str(src_path.resolve())
    raw_bytes = src_path.read_bytes()

    cmd = [clang_bin, "-fsyntax-only", "-Xclang", "-ast-dump=json", *clang_args, target_abs]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    if "fatal error:" in proc.stderr:
        raise RuntimeError(f"clang ast-dump fatal error on {src_path}:\n{proc.stderr[:2000]}")
    if not proc.stdout.strip():
        raise RuntimeError(f"clang ast-dump failed on {src_path}:\n{proc.stderr[:2000]}")
    try:
        doc = json.loads(proc.stdout)
    except json.JSONDecodeError as ex:
        raise RuntimeError(f"JSON decode failed for {src_path}: {ex}\n{proc.stderr[:1000]}") from ex

    span_map: dict[int, tuple[int, int, str]] = {}
    state = ["", ""]
    propagate_files(doc, state, target_abs, span_map, raw_bytes)

    replaces: list[tuple[int, int, bytes]] = []
    wraps: list[tuple[int, int, int, bytes, bytes]] = []
    handled_ids: set[int] = set()
    order_ctr = [0]

    def next_order() -> int:
        order_ctr[0] += 1
        return order_ctr[0]

    def get_span(n: dict[str, Any]) -> tuple[int, int] | None:
        info = span_map.get(id(n))
        return (info[0], info[1]) if info else None

    def add_replace(sp: tuple[int, int], text: str) -> None:
        replaces.append((sp[0], sp[1], text.encode("utf-8")))

    def add_wrap(sp: tuple[int, int], pre: str, suf: str, order: int | None = None) -> None:
        o = next_order() if order is None else order
        wraps.append((sp[0], sp[1], o, pre.encode("utf-8"), suf.encode("utf-8")))

    def is_inside_excluded(sp: tuple[int, int], excl: list[tuple[int, int]]) -> bool:
        return any(sp[0] < e[1] and sp[1] > e[0] for e in excl)

    # Lines containing explicit local `(* __ptr32 *)` fn-ptr declarations/casts in .c files.
    excluded_spans: list[tuple[int, int]] = []
    line_off = 0
    for line in raw_bytes.splitlines(keepends=True):
        ls = line.decode("utf-8", errors="ignore")
        if "__ptr32" in ls and re.search(r"\(\s*\*\s*__ptr32\b", ls):
            excluded_spans.append((line_off, line_off + len(line)))
        line_off += len(line)

    # Emit exact token-level replaces for data `__ptr32` type spellings in .c files.
    replaces.extend(_find_type_spelling_replaces(raw_bytes, excluded_spans))

    def walk(node: dict[str, Any], parent_kind: str = "", bool_ctx: bool = False) -> None:
        nid = id(node)
        if nid in handled_ids:
            return
        my_order = next_order()
        k = node.get("kind", "")
        inner = node.get("inner") or []
        sp = get_span(node)

        # ---- 1. CallExpr calling through a __ptr32 function pointer ----
        if k == "CallExpr" and len(inner) >= 1:
            callee = inner[0]
            cq = get_qual(callee)
            if is_fn_ptr32_lval_rval(callee):
                csp = get_span(callee)
                if csp and not is_inside_excluded(csp, excluded_spans):
                    nat = to_native_fn_type(cq)
                    handled_ids.add(id(callee))
                    add_wrap(csp, f"(({nat})Ac_FnUnwrap(", "))", my_order)
                    # Still walk inside callee (e.g. a->b->cb() needs a->b unwrapped!).
                    for cch in (callee.get("inner") or []):
                        if isinstance(cch, dict):
                            walk(cch, callee.get("kind", ""), False)
                for arg in inner[1:]:
                    walk(arg, k, False)
                return

        # ---- 2. Assignment LHS = RHS ----
        if k == "BinaryOperator" and node.get("opcode") == "=" and len(inner) == 2:
            lhs, rhs = inner[0], inner[1]
            lq = get_qual(lhs)
            lsp, rsp = get_span(lhs), get_span(rhs)
            # 2a. Function pointer assignment
            if is_fn_ptr32_type(lq):
                if lsp and rsp and not is_inside_excluded(rsp, excluded_spans):
                    if not is_fn_ptr32_lval_rval(rhs):
                        handled_ids.add(id(rhs))
                        if is_null_expr(rhs):
                            add_replace(rsp, "Ac_FnWrap((const void *)0)")
                        else:
                            add_wrap(rsp, "Ac_FnWrap((const void *)(uintptr_t)(", "))", my_order)
                            walk(rhs, k, False)
                    else:
                        handled_ids.add(id(rhs))
                        for rch in (rhs.get("inner") or []):
                            if isinstance(rch, dict):
                                walk(rch, rhs.get("kind", ""), False)
                handled_ids.add(id(lhs))
                for lch in (lhs.get("inner") or []):
                    if isinstance(lch, dict):
                        walk(lch, lhs.get("kind", ""), False)
                return
            # 2b. Data __ptr32 assignment: L = R  ==>  ((T *)Ps1_PtrAssign(&(L), (const void *)(uintptr_t)(R)))
            if is_data_ptr32_type(lq):
                if lsp and rsp and not is_inside_excluded(lsp, excluded_spans) and not is_inside_excluded(rsp, excluded_spans):
                    nat = to_native_data_type(lq)
                    add_wrap((lsp[0], rsp[1]), f"(({nat})Ps1_PtrAssign(&(", ")))", my_order)
                    # Replace the `=` token gap between lsp[1] and rsp[0]
                    add_replace((lsp[1], rsp[0]), "), (const void *)(uintptr_t)(")
                    handled_ids.add(id(lhs))
                    for lch in (lhs.get("inner") or []):
                        if isinstance(lch, dict):
                            walk(lch, lhs.get("kind", ""), False)
                    walk(rhs, k, False)
                    return

        # ---- 2c. Compound assignment L += N / L -= N on data __ptr32 ----
        if k == "CompoundAssignOperator" and node.get("opcode") in ("+=", "-=") and len(inner) == 2:
            lhs, rhs = inner[0], inner[1]
            lq = get_qual(lhs)
            lsp, rsp = get_span(lhs), get_span(rhs)
            if is_data_ptr32_type(lq) and lsp and rsp and not is_inside_excluded(lsp, excluded_spans):
                nat = to_native_data_type(lq)
                step_t = "u8 *" if nat == "void *" else nat
                op = "+" if node.get("opcode") == "+=" else "-"
                add_wrap(
                    (lsp[0], rsp[1]),
                    "({ volatile AcPtr32 *_p32 = &(",
                    f"); _p32->v = Ps1_PtrTo32(_v); ({nat})_v; }})",
                    my_order,
                )
                add_replace((lsp[1], rsp[0]), f"); {step_t} _v = (({step_t})Ps1_PtrFrom32(_p32->v)) {op} (")
                handled_ids.add(id(lhs))
                for lch in (lhs.get("inner") or []):
                    if isinstance(lch, dict):
                        walk(lch, lhs.get("kind", ""), False)
                walk(rhs, k, False)
                return

        # ---- 2d. Prefix/Postfix ++ / -- on data __ptr32 ----
        if k == "UnaryOperator" and node.get("opcode") in ("++", "--") and len(inner) == 1:
            sub = inner[0]
            sq = get_qual(sub)
            ssp = get_span(sub)
            if is_data_ptr32_type(sq) and sp and ssp and not is_inside_excluded(sp, excluded_spans):
                nat = to_native_data_type(sq)
                step_t = "u8 *" if nat == "void *" else nat
                op = "+" if node.get("opcode") == "++" else "-"
                is_postfix = bool(node.get("isPostfix", False))
                if is_postfix:
                    add_wrap(
                        sp,
                        "({ volatile AcPtr32 *_p32 = &(",
                        "",
                        my_order,
                    )
                    add_replace((ssp[1], sp[1]), f"); {step_t} _old = ({step_t})Ps1_PtrFrom32(_p32->v); _p32->v = Ps1_PtrTo32(_old {op} 1); ({nat})_old; }})")
                else:
                    add_replace((sp[0], ssp[0]), "({ volatile AcPtr32 *_p32 = &(")
                    add_wrap(
                        (ssp[0], sp[1]),
                        "",
                        f"); {step_t} _v = (({step_t})Ps1_PtrFrom32(_p32->v)) {op} 1; _p32->v = Ps1_PtrTo32(_v); ({nat})_v; }})",
                        my_order,
                    )
                handled_ids.add(id(sub))
                for sch in (sub.get("inner") or []):
                    if isinstance(sch, dict):
                        walk(sch, sub.get("kind", ""), False)
                return

        # ---- 3. Equality comparisons A == B / A != B involving __ptr32 fn-ptr ----
        if k == "BinaryOperator" and node.get("opcode") in ("==", "!=") and len(inner) == 2:
            a, b = inner[0], inner[1]
            a32 = is_fn_ptr32_lval_rval(a)
            b32 = is_fn_ptr32_lval_rval(b)
            if a32 or b32:
                asp = get_span(a)
                bsp = get_span(b)
                if asp and bsp and not is_inside_excluded(asp, excluded_spans) and not is_inside_excluded(bsp, excluded_spans):
                    if a32 and b32:
                        add_wrap(asp, "(", ").id", my_order)
                        add_wrap(bsp, "(", ").id", my_order)
                        for ch in (a.get("inner") or []):
                            if isinstance(ch, dict):
                                walk(ch, a.get("kind", ""), False)
                        for ch in (b.get("inner") or []):
                            if isinstance(ch, dict):
                                walk(ch, b.get("kind", ""), False)
                    elif a32 and is_null_expr(b):
                        add_wrap(asp, "(", ").id", my_order)
                        add_replace(bsp, "0u")
                        for ch in (a.get("inner") or []):
                            if isinstance(ch, dict):
                                walk(ch, a.get("kind", ""), False)
                    elif b32 and is_null_expr(a):
                        add_replace(asp, "0u")
                        add_wrap(bsp, "(", ").id", my_order)
                        for ch in (b.get("inner") or []):
                            if isinstance(ch, dict):
                                walk(ch, b.get("kind", ""), False)
                    elif a32:
                        add_wrap(asp, "Ac_FnUnwrap(", ")", my_order)
                        add_wrap(bsp, "(const void *)(uintptr_t)(", ")", my_order)
                        for ch in (a.get("inner") or []):
                            if isinstance(ch, dict):
                                walk(ch, a.get("kind", ""), False)
                        walk(b, k, False)
                    else:
                        add_wrap(asp, "(const void *)(uintptr_t)(", ")", my_order)
                        add_wrap(bsp, "Ac_FnUnwrap(", ")", my_order)
                        walk(a, k, False)
                        for ch in (b.get("inner") or []):
                            if isinstance(ch, dict):
                                walk(ch, b.get("kind", ""), False)
                    handled_ids.add(id(a))
                    handled_ids.add(id(b))
                    return

        # ---- 4. Logical operators &&, ||, ! ----
        if k == "UnaryOperator" and node.get("opcode") == "!" and len(inner) == 1:
            walk(inner[0], k, True)
            return
        if k == "BinaryOperator" and node.get("opcode") in ("&&", "||") and len(inner) == 2:
            walk(inner[0], k, True)
            walk(inner[1], k, True)
            return

        # ---- 5. Control-flow condition slots -> boolean context on child 0 ----
        if k in ("IfStmt", "WhileStmt", "ConditionalOperator") and inner:
            walk(inner[0], k, True)
            for ch in inner[1:]:
                walk(ch, k, False)
            return
        if k == "DoStmt" and len(inner) >= 2:
            walk(inner[0], k, False)
            walk(inner[1], k, True)
            return
        if k == "ForStmt" and len(inner) >= 3:
            for i, ch in enumerate(inner):
                walk(ch, k, i == 2)
            return

        # ---- 6. ImplicitCastExpr AddressSpaceConversion from __ptr32 fn-ptr -> native ptr ----
        if k == "ImplicitCastExpr" and node.get("castKind") == "AddressSpaceConversion" and len(inner) == 1:
            sub = inner[0]
            if is_fn_ptr32_lval_rval(sub):
                ssp = get_span(sub)
                if ssp and not is_inside_excluded(ssp, excluded_spans):
                    tgt = get_qual(node)
                    if is_fn_ptr32_type(tgt):
                        tgt = to_native_fn_type(tgt)
                    handled_ids.add(id(sub))
                    add_wrap(ssp, f"(({tgt})Ac_FnUnwrap(", "))", my_order)
                    for ch in (sub.get("inner") or []):
                        if isinstance(ch, dict):
                            walk(ch, sub.get("kind", ""), False)
                    return

        # ---- 7. CStyleCastExpr ----
        if k == "CStyleCastExpr" and len(inner) == 1:
            sub = inner[0]
            ck = node.get("castKind", "")
            ssp = get_span(sub)
            # 7a. Casting __ptr32 fn-ptr directly
            if is_fn_ptr32_lval_rval(sub):
                if ssp and not is_inside_excluded(ssp, excluded_spans):
                    handled_ids.add(id(sub))
                    if is_int32_type(node):
                        add_wrap(ssp, "(", ").id", my_order)
                    else:
                        tgt = get_qual(node)
                        if "void *" in tgt or "(*)" in tgt or "(* " in tgt or "uptr" in tgt or "uintptr" in tgt:
                            add_wrap(ssp, "Ac_FnUnwrap(", ")", my_order)
                        else:
                            add_wrap(ssp, "((uintptr_t)Ac_FnUnwrap(", "))", my_order)
                    for ch in (sub.get("inner") or []):
                        if isinstance(ch, dict):
                            walk(ch, sub.get("kind", ""), False)
                    return
            # 7b. Casting pointer -> 32-bit int
            if is_int32_type(node) and ck == "PointerToIntegral":
                if sp and ssp and not is_inside_excluded(sp, excluded_spans) and not is_inside_excluded(ssp, excluded_spans):
                    is_fn = is_native_fn_ptr_type(get_qual(sub)) or sub.get("castKind") == "FunctionToPointerDecay"
                    helper = "Ac_FnTo32" if is_fn else "Ps1_PtrTo32"
                    add_wrap(ssp, f"{helper}((const void *)(uintptr_t)(", "))", my_order)
                    walk(sub, k, False)
                    return
            # 7c. Casting 32-bit int -> pointer
            if ck == "IntegralToPointer" and is_int32_type(sub):
                if sp and ssp and not is_inside_excluded(sp, excluded_spans) and not is_inside_excluded(ssp, excluded_spans):
                    add_wrap(ssp, "Ps1_PtrFrom32((uint32_t)(", "))", my_order)
                    walk(sub, k, False)
                    return

        # ---- 7d. ImplicitCastExpr PointerToIntegral / IntegralToPointer ----
        if k == "ImplicitCastExpr" and len(inner) == 1:
            sub = inner[0]
            ck = node.get("castKind", "")
            if ck == "PointerToIntegral" and is_int32_type(node):
                if sp and not is_inside_excluded(sp, excluded_spans):
                    tgt = get_qual(node)
                    is_fn = is_native_fn_ptr_type(get_qual(sub)) or sub.get("castKind") == "FunctionToPointerDecay"
                    helper = "Ac_FnTo32" if is_fn else "Ps1_PtrTo32"
                    add_wrap(sp, f"(({tgt}){helper}((const void *)(uintptr_t)(", ")))", my_order)
                    walk(sub, k, False)
                    return
            if ck == "IntegralToPointer" and is_int32_type(sub):
                if sp and not is_inside_excluded(sp, excluded_spans):
                    tgt = get_qual(node)
                    if is_data_ptr32_type(tgt):
                        tgt = to_native_data_type(tgt)
                    elif is_fn_ptr32_type(tgt):
                        tgt = to_native_fn_type(tgt)
                    add_wrap(sp, f"(({tgt})Ps1_PtrFrom32((uint32_t)(", ")))", my_order)
                    walk(sub, k, False)
                    return

        # ---- 8. Boolean test directly on a __ptr32 fn-ptr lval ----
        if bool_ctx and is_fn_ptr32_lval_rval(node):
            if sp and not is_inside_excluded(sp, excluded_spans):
                handled_ids.add(nid)
                add_wrap(sp, "((", ").id != 0u)", my_order)
                for ch in inner:
                    if isinstance(ch, dict):
                        walk(ch, k, False)
                return

        # ---- 9. Standalone LValueToRValue of __ptr32 fn-ptr ----
        if k == "ImplicitCastExpr" and node.get("castKind") == "LValueToRValue" and is_fn_ptr32_type(get_qual(node)):
            if sp and not is_inside_excluded(sp, excluded_spans):
                nat = to_native_fn_type(get_qual(node))
                handled_ids.add(nid)
                add_wrap(sp, f"(({nat})Ac_FnUnwrap(", "))", my_order)
                for ch in inner:
                    if isinstance(ch, dict):
                        walk(ch, k, False)
                return

        # ---- 10. LValueToRValue of data `T * __ptr32` -> ((T *)Ps1_PtrFrom32((sub).v)) ----
        if k == "ImplicitCastExpr" and node.get("castKind") == "LValueToRValue" and is_data_ptr32_type(get_qual(node)):
            if sp and not is_inside_excluded(sp, excluded_spans) and raw_bytes[sp[0]:sp[1]] != b"PLAYER":
                nat = to_native_data_type(get_qual(node))
                handled_ids.add(nid)
                add_wrap(sp, f"(({nat})Ps1_PtrFrom32((", ").v))", my_order)
                # Walk inside the lvalue so nested `a->b->c` unwraps `a->b` inside!
                for ch in inner:
                    if isinstance(ch, dict):
                        walk(ch, k, False)
                return

        for ch in inner:
            if isinstance(ch, dict):
                walk(ch, k, False)

    walk(doc)

    # Apply targeted rewrites for the ~28 explicit `(* __ptr32 *)` lines.
    for lo, hi in excluded_spans:
        ls = raw_bytes[lo:hi].decode("utf-8", errors="ignore")
        new_ls = _rewrite_fn_ptr32_line(ls)
        if new_ls != ls:
            add_replace((lo, hi), new_ls)

    inc_off = find_include_insert_offset(raw_bytes)
    inc_snippet = b'#include "ac1_ram_syms.h"\n'
    out_bytes = _apply_composable_edits(raw_bytes, replaces, wraps, inc_off, inc_snippet)

    out_text = out_bytes.decode("utf-8", errors="ignore")
    leftovers = _find_remaining_ptr32(out_text, src_path.name)
    if leftovers:
        preview = "\n  ".join(leftovers[:20])
        raise RuntimeError(f"Source transform left {len(leftovers)} active __ptr32 lines:\n  {preview}")

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(out_bytes)


def run_batch(manifest_path: pathlib.Path, clang_bin: str, jobs: int) -> None:
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    src_inc = pathlib.Path(manifest["src_include"])
    dst_inc = pathlib.Path(manifest["dst_include"])
    transform_headers(src_inc, dst_inc)

    items = manifest["sources"]
    with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, jobs)) as ex:
        futs = []
        for item in items:
            futs.append(
                ex.submit(
                    transform_source,
                    pathlib.Path(item["src"]),
                    pathlib.Path(item["dst"]),
                    clang_bin,
                    item["args"],
                )
            )
        for fut in concurrent.futures.as_completed(futs):
            fut.result()


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--mode", choices=("headers", "source", "batch"), required=True)
    ap.add_argument("--clang", default="clang")
    ap.add_argument("--src-inc")
    ap.add_argument("--dst-inc")
    ap.add_argument("--src")
    ap.add_argument("--dst")
    ap.add_argument("--manifest")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("clang_args", nargs=argparse.REMAINDER)
    args = ap.parse_args()

    extra = list(args.clang_args)
    if extra and extra[0] == "--":
        extra = extra[1:]

    if args.mode == "headers":
        transform_headers(pathlib.Path(args.src_inc), pathlib.Path(args.dst_inc))
    elif args.mode == "source":
        transform_source(pathlib.Path(args.src), pathlib.Path(args.dst), args.clang, extra)
    elif args.mode == "batch":
        run_batch(pathlib.Path(args.manifest), args.clang, args.jobs)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
