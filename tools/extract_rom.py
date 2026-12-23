#!/usr/bin/env python3
"""Extract a PlayStation Armored Core disc image (.cue/.bin) into assets/<game>/.

Supports:
  - Armored Core (USA, SCUS-94182 or Reprint SLUS-01323)
  - Armored Core: Project Phantasma (USA, SLUS-00670)
  - Armored Core: Master of Arena (USA, SLUS-01030 / SLUS-01081)

Output layout under --out (default: assets/<game>):
  disc/<relpath>     Regular files extracted as Mode 2 Form 1 (2048 B/sector);
                     .XA and .STR streams extracted as raw 2336 B/sector (subheader + data).
  fdat/FDAT_NNN.BIN  Unpacked entries from GG/COM/FDAT.T.
  disc_index.txt     LBA-sorted index read by host/disc_fs.c.

Pure Python 3 standard library. No copyrighted game data is stored in this repository.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import pathlib
import re
import stat
import struct
import sys

SECTOR_RAW = 2352
MODE2_SUBHDR_OFF = 16
MODE2_XA_SIZE = 2336
MODE2_F1_OFF = 24
MODE2_F1_SIZE = 2048

BOOT_HASHES = {
    "ee884a2cb3ce30bc13255142fecd5a2f02ba04ad": ("ac1", ("SCUS_941.82", "SLUS_013.23")),
    "da86650bea31f93d22cab9e390e5260bbf0944cd": ("pp", ("SLUS_006.70",)),
    "a96ad7b9cd6b43cf2e17065ed18c5b68c19d6f2f": ("moa", ("SLUS_010.30", "SLUS_010.81")),
}

ALL_BOOT_NAMES = {
    "SCUS_941.82",
    "SLUS_013.23",
    "SLUS_006.70",
    "SLUS_010.30",
    "SLUS_010.81",
}

# Files whose contents legitimately vary between disc pressings or Disc 1/Disc 2.
VARIANT_IGNORE_HASH = {
    "SYSTEM.CNF",
    "GG/COM/CD.DAT",
}


def resolve_bin_from_cue(cue_path: pathlib.Path) -> pathlib.Path:
    text = cue_path.read_text(encoding="utf-8", errors="ignore")
    m = re.search(r'^\s*FILE\s+"([^"]+)"', text, re.MULTILINE | re.IGNORECASE)
    if not m:
        m = re.search(r'^\s*FILE\s+(\S+)', text, re.MULTILINE | re.IGNORECASE)
    if not m:
        raise ValueError(f"Could not find a FILE entry in {cue_path}")
    bin_path = cue_path.parent / m.group(1)
    if not bin_path.is_file():
        raise FileNotFoundError(f"BIN file referenced by CUE not found: {bin_path}")
    return bin_path


def resolve_image(input_path: pathlib.Path) -> pathlib.Path:
    suffix = input_path.suffix.lower()
    if suffix == ".chd":
        raise SystemExit(
            "CHD input is not supported directly yet. Convert it first with:\n"
            f'  chdman extractcd -i "{input_path}" -o out.cue\n'
            "Then run this script on out.cue."
        )
    if suffix == ".cue":
        return resolve_bin_from_cue(input_path)
    if suffix in (".bin", ".img", ".iso"):
        if not input_path.is_file():
            raise FileNotFoundError(f"Image not found: {input_path}")
        return input_path
    raise SystemExit(f"Unsupported image extension '{input_path.suffix}'. Pass a .cue or .bin file.")


class IsoReader:
    def __init__(self, bin_path: pathlib.Path):
        self.bin_path = bin_path
        self.f = bin_path.open("rb")
        self.total_sectors = bin_path.stat().st_size // SECTOR_RAW
        pvd = self.read_f1_sector(16)
        if pvd[1:6] != b"CD001":
            raise ValueError(
                f"Expected ISO9660 MODE2/2352 PVD ('CD001') at LBA 16 in {bin_path}, got {pvd[1:6]!r}"
            )
        self.root_lba = struct.unpack_from("<I", pvd, 156 + 2)[0]
        self.root_size = struct.unpack_from("<I", pvd, 156 + 10)[0]

    def close(self) -> None:
        self.f.close()

    def __enter__(self) -> "IsoReader":
        return self

    def __exit__(self, exc_type, exc, tb) -> None:
        self.close()

    def read_f1_sector(self, lba: int) -> bytes:
        self.f.seek(lba * SECTOR_RAW + MODE2_F1_OFF)
        data = self.f.read(MODE2_F1_SIZE)
        if len(data) != MODE2_F1_SIZE:
            raise EOFError(f"Short read at LBA {lba}")
        return data

    def read_xa_sector(self, lba: int) -> bytes:
        self.f.seek(lba * SECTOR_RAW + MODE2_SUBHDR_OFF)
        data = self.f.read(MODE2_XA_SIZE)
        if len(data) != MODE2_XA_SIZE:
            raise EOFError(f"Short XA read at LBA {lba}")
        return data

    def read_file_f1(self, lba: int, size: int) -> bytes:
        sectors = (size + MODE2_F1_SIZE - 1) // MODE2_F1_SIZE
        chunks = [self.read_f1_sector(lba + i) for i in range(sectors)]
        return b"".join(chunks)[:size]

    def list_files(self) -> list[dict]:
        files: list[dict] = []

        def walk(dir_lba: int, dir_size: int, prefix: str) -> None:
            dir_secs = (dir_size + MODE2_F1_SIZE - 1) // MODE2_F1_SIZE
            buf = b"".join(self.read_f1_sector(dir_lba + i) for i in range(dir_secs))
            pos = 0
            while pos < len(buf):
                rlen = buf[pos]
                if rlen == 0:
                    next_sec = ((pos // MODE2_F1_SIZE) + 1) * MODE2_F1_SIZE
                    if next_sec <= pos:
                        break
                    pos = next_sec
                    continue
                lba = struct.unpack_from("<I", buf, pos + 2)[0]
                size = struct.unpack_from("<I", buf, pos + 10)[0]
                flags = buf[pos + 25]
                nlen = buf[pos + 32]
                raw_name = buf[pos + 33 : pos + 33 + nlen]
                pos += rlen
                if raw_name in (b"\x00", b"\x01"):
                    continue
                name = raw_name.decode("ascii", errors="ignore").split(";", 1)[0]
                rel = f"{prefix}/{name}" if prefix else name
                if flags & 0x02:
                    walk(lba, size, rel)
                else:
                    sectors = (size + MODE2_F1_SIZE - 1) // MODE2_F1_SIZE
                    is_xa = name.upper().endswith((".XA", ".STR"))
                    files.append(
                        {
                            "path": rel,
                            "lba": lba,
                            "size": size,
                            "sectors": sectors,
                            "mode": "xa" if is_xa else "f1",
                        }
                    )

        walk(self.root_lba, self.root_size, "")
        files.sort(key=lambda e: e["lba"])
        return files


def sha1_file_entry(iso: IsoReader, entry: dict) -> str:
    h = hashlib.sha1()
    if entry["mode"] == "xa":
        for i in range(entry["sectors"]):
            h.update(iso.read_xa_sector(entry["lba"] + i))
    else:
        remaining = entry["size"]
        for i in range(entry["sectors"]):
            chunk = iso.read_f1_sector(entry["lba"] + i)
            if remaining < len(chunk):
                chunk = chunk[:remaining]
            h.update(chunk)
            remaining -= len(chunk)
    return h.hexdigest()


def detect_game(iso: IsoReader, files: list[dict], forced_game: str | None) -> tuple[str, str, str]:
    root_map = {e["path"].upper(): e for e in files if "/" not in e["path"]}
    for name in sorted(ALL_BOOT_NAMES):
        entry = root_map.get(name)
        if not entry:
            continue
        boot_bytes = iso.read_file_f1(entry["lba"], entry["size"])
        digest = hashlib.sha1(boot_bytes).hexdigest()
        match = BOOT_HASHES.get(digest)
        if match:
            game, _valid_names = match
            if forced_game and forced_game != game:
                raise SystemExit(
                    f"Disc detected as '{game}' ({entry['path']} SHA-1 {digest}), "
                    f"which does not match --game {forced_game}."
                )
            return game, entry["path"], digest
        raise SystemExit(
            f"Unrecognized or patched boot executable: {entry['path']} (SHA-1 {digest}).\n"
            "Only clean retail USA dumps are supported."
        )
    raise SystemExit("No supported Armored Core USA boot executable found on disc.")


def canonical_manifest_key(game: str, rel_path: str) -> str:
    upper = rel_path.upper()
    if "/" not in upper and upper in ALL_BOOT_NAMES:
        return "@BOOT_EXE"
    return upper


def write_manifest(path: pathlib.Path, game: str, boot_sha1: str, files: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = [
        f"# Hash-only disc manifest for {game} (no game data).",
        f"# boot_sha1={boot_sha1}",
        "# <mode> <size> <sha1> <path>",
    ]
    for e in files:
        key = canonical_manifest_key(game, e["path"])
        if e["path"].upper() in VARIANT_IGNORE_HASH:
            lines.append(f"{e['mode']} {e['size']} * {e['path']}")
        else:
            lines.append(f"{e['mode']} {e['size']} {e['sha1']} {key if key == '@BOOT_EXE' else e['path']}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def verify_manifest(manifest_path: pathlib.Path, game: str, files: list[dict]) -> None:
    expected: dict[str, tuple[str, int, str]] = {}
    for line in manifest_path.read_text(encoding="utf-8").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        mode, size_s, digest, mpath = line.split(None, 3)
        expected[mpath.upper()] = (mode, int(size_s), digest)

    actual: dict[str, dict] = {}
    for e in files:
        k = canonical_manifest_key(game, e["path"])
        actual[k] = e

    errors: list[str] = []
    for k, (mode, size, digest) in sorted(expected.items()):
        if k not in actual:
            errors.append(f"missing: {k}")
            continue
        e = actual[k]
        if e["mode"] != mode:
            errors.append(f"mode mismatch on {k}: got {e['mode']}, want {mode}")
        if digest == "*":
            continue
        if e["size"] != size:
            errors.append(f"size mismatch on {k}: got {e['size']}, want {size}")
        if e["sha1"] != digest:
            errors.append(f"SHA-1 mismatch on {k}: got {e['sha1']}, want {digest}")

    if errors:
        raise SystemExit(
            f"Manifest verification failed ({manifest_path}):\n  " + "\n  ".join(errors[:20])
        )


def unpack_fdat(fdat_path: pathlib.Path, out_dir: pathlib.Path) -> int:
    data = fdat_path.read_bytes()
    if len(data) < 4:
        return 0
    count = struct.unpack_from("<H", data, 0)[0]
    sectors = struct.unpack_from(f"<{count + 1}H", data, 2)
    out_dir.mkdir(parents=True, exist_ok=True)
    written = 0
    for i in range(count):
        a = sectors[i] * MODE2_F1_SIZE
        b = sectors[i + 1] * MODE2_F1_SIZE
        if b <= a:
            continue
        (out_dir / f"FDAT_{i:03d}.BIN").write_bytes(data[a:b])
        written += 1
    return written


def extract_files(iso: IsoReader, files: list[dict], out_dir: pathlib.Path) -> None:
    disc_dir = out_dir / "disc"
    disc_dir.mkdir(parents=True, exist_ok=True)
    for e in files:
        dst = disc_dir / e["path"]
        dst.parent.mkdir(parents=True, exist_ok=True)
        with dst.open("wb") as out:
            if e["mode"] == "xa":
                for i in range(e["sectors"]):
                    out.write(iso.read_xa_sector(e["lba"] + i))
            else:
                remaining = e["size"]
                for i in range(e["sectors"]):
                    chunk = iso.read_f1_sector(e["lba"] + i)
                    if remaining < len(chunk):
                        chunk = chunk[:remaining]
                    out.write(chunk)
                    remaining -= len(chunk)


def write_disc_index(path: pathlib.Path, game: str, boot_name: str, boot_sha1: str, files: list[dict]) -> None:
    lines = [
        f"# game={game}",
        f"# boot={boot_name} {boot_sha1}",
        "# <lba> <sectors> <size> <f1|xa> <sha1> <path>",
    ]
    for e in files:
        lines.append(
            f"{e['lba']} {e['sectors']} {e['size']} {e['mode']} {e['sha1']} {e['path']}"
        )
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> int:
    repo_root = pathlib.Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description="Extract and verify Armored Core PS1 disc images.")
    ap.add_argument("image", help="Path to .cue or .bin disc image (MODE2/2352)")
    ap.add_argument("--out", help="Output directory (default: assets/<game>)")
    ap.add_argument("--game", choices=("ac1", "pp", "moa"), help="Assert detected game id")
    ap.add_argument("--verify-only", action="store_true", help="Hash/verify without extracting files")
    ap.add_argument("--write-manifest", help="Write hash-only manifest to PATH")
    args = ap.parse_args()

    bin_path = resolve_image(pathlib.Path(args.image))
    with IsoReader(bin_path) as iso:
        files = iso.list_files()
        game, boot_name, boot_sha1 = detect_game(iso, files, args.game)
        print(f"Detected {game}: {boot_name} ({boot_sha1}), {len(files)} files")

        for e in files:
            e["sha1"] = sha1_file_entry(iso, e)

        if args.write_manifest:
            mp = pathlib.Path(args.write_manifest)
            write_manifest(mp, game, boot_sha1, files)
            print(f"Wrote manifest: {mp} ({len(files)} entries)")
        else:
            mp = repo_root / "configs" / game / "manifest.txt"
            if mp.is_file():
                verify_manifest(mp, game, files)
                print(f"Verified OK against {mp.relative_to(repo_root)}")
            else:
                print(f"No manifest at {mp}; skipping manifest verification.")

        if args.verify_only:
            return 0

        out_dir = pathlib.Path(args.out) if args.out else (repo_root / "assets" / game)
        extract_files(iso, files, out_dir)
        fdat_path = out_dir / "disc" / "GG" / "COM" / "FDAT.T"
        if fdat_path.is_file():
            n = unpack_fdat(fdat_path, out_dir / "fdat")
            print(f"Unpacked {n} entries from GG/COM/FDAT.T -> {out_dir / 'fdat'}")
        index_path = out_dir / "disc_index.txt"
        write_disc_index(index_path, game, boot_name, boot_sha1, files)
        print(f"Wrote disc index: {index_path}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
