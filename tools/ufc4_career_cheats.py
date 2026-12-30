#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""UFC4MONS Module 15: Offline Career Save Editor (Verified EA CRC-64/WE + Atomic .bak).

Strict safety rules (docs/15_CAREER_CHEATS.md):
- Offline Career mode only (CAREERSAVE0); never touches online profiles or trophies.
- Validates Title ID (CUSA14209 / CUSA14204), INDEX/DATA extents, and EA CRC-64/WE checksums
  (poly 0x42f0e1eba9ea3693, init ~0, xorout ~0 — verified 8/8 against CUSA14209 28.00).
- Always creates an atomic .bak backup of CAREERSAVE0 before any mutation and writes atomically.
- Evolution Points and money live in the career database (fran_tk_active_data, zlib), in the
  FighterGrowthManager and UserFighter tables; both checked on the game's own career screen
  (tools/qa_career_cheats.py). career_fighter_data's AvailableRatingCash is ignored by the game.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import sys
import zlib

SUPPORTED_TITLES = frozenset({"CUSA14209", "CUSA14204"})
TITLE_RE = re.compile(r"CUSA\d{5}")
EVO_BITS = 0x3FFF  # the value's 14 bits: 50,000 showed as 848; the rest of the word is another field
MAX_EVO_POINTS = 9_999
MAX_MONEY = 50_000_000  # the largest values seen working in the game
#: field -> (table with one record, words in the record, fields, word of the value), 28.00.
DB_FIELDS = {"evo": (b"FighterGrowthManager", 15, 16, 13), "money": (b"UserFighter", 31, 59, 16)}
CRC64_POLY = 0x42F0E1EBA9EA3693
MASK64 = 0xFFFFFFFFFFFFFFFF


def _build_crc64_table() -> tuple[int, ...]:
    tbl = []
    for i in range(256):
        crc = i << 56
        for _ in range(8):
            crc = (((crc << 1) ^ CRC64_POLY) if (crc & (1 << 63)) else (crc << 1)) & MASK64
        tbl.append(crc)
    return tuple(tbl)


_CRC64_TABLE = _build_crc64_table()


def ea_crc64(data: bytes, init: int = MASK64, finalize: bool = True) -> int:
    """Exact EA Saveload CRC-64/WE (matches boot-linked.bin @ 0x694158)."""
    crc = init
    tbl = _CRC64_TABLE
    for b in data:
        crc = ((crc << 8) & MASK64) ^ tbl[((crc >> 56) ^ b) & 0xFF]
    return (~crc & MASK64) if finalize else crc


class CareerSaveError(Exception):
    """Raised when a Career save fails validation, backup, or safety checks."""


@dataclass
class IndexEntry:
    name: str
    raw_name: bytes
    extents: list[tuple[int, int, int, int]]  # (start, end, p1, p2)
    raw_bytes: bytes


@dataclass(frozen=True)
class CareerInspection:
    slot_dir: Path
    title_id: str
    fighter_name: str
    evo_points: int | None
    money: int | None
    wins: int | None
    losses: int | None
    entries_count: int
    crc_verified: int
    crc_total: int
    write_supported: bool


def _parse_index_and_data(slot_dir: Path) -> list[IndexEntry]:
    idx = (slot_dir / "INDEX").read_bytes()
    data = (slot_dir / "DATA").read_bytes()
    entries: list[IndexEntry] = []
    off = 0
    while off < len(idx):
        if off + 48 > len(idx):
            raise CareerSaveError(f"Truncated INDEX header at offset {off}")
        raw_name = idx[off : off + 32]
        name = raw_name.split(b"\x00", 1)[0].decode("ascii", errors="replace")
        num_ext, total_size = struct.unpack_from("<QQ", idx, off + 32)
        off += 48
        if off + num_ext * 32 > len(idx):
            raise CareerSaveError(f"Truncated INDEX extents for '{name}'")
        buf = bytearray()
        exts: list[tuple[int, int, int, int]] = []
        for _ in range(num_ext):
            s, e, p1, p2 = struct.unpack_from("<QQQQ", idx, off)
            off += 32
            if e < s or e > len(data):
                raise CareerSaveError(f"Out-of-range extent ({s:#x}..{e:#x}) for '{name}'")
            exts.append((s, e, p1, p2))
            buf.extend(data[s:e])
        if len(buf) != total_size:
            raise CareerSaveError(f"Size mismatch for '{name}': expected {total_size}, got {len(buf)}")
        entries.append(IndexEntry(name=name, raw_name=raw_name, extents=exts, raw_bytes=bytes(buf)))
    return entries


def _write_index_and_data_atomic(slot_dir: Path, entries: list[IndexEntry]) -> None:
    """Repack DATA contiguously and rebuild INDEX atomically (1 extent per entry)."""
    new_data = bytearray()
    new_idx = bytearray()
    for ent in entries:
        start = len(new_data)
        new_data.extend(ent.raw_bytes)
        end = len(new_data)
        new_idx.extend(ent.raw_name.ljust(32, b"\x00")[:32])
        new_idx.extend(struct.pack("<QQ", 1, len(ent.raw_bytes)))
        new_idx.extend(struct.pack("<QQQQ", start, end, 0, 0))

    tmp_data = slot_dir / "DATA.tmp"
    tmp_idx = slot_dir / "INDEX.tmp"
    tmp_data.write_bytes(bytes(new_data))
    tmp_idx.write_bytes(bytes(new_idx))
    tmp_data.replace(slot_dir / "DATA")
    tmp_idx.replace(slot_dir / "INDEX")


def _extract_fighter_json(cfd_raw: bytes) -> tuple[bytes, bytes, bytes]:
    """Split career_fighter_data.raw into (prefix_24_plus_80, json_bytes, tail_bytes)."""
    if len(cfd_raw) < 24 + 80:
        raise CareerSaveError("career_fighter_data is too small.")
    payload = cfd_raw[24:]
    u64_1 = struct.unpack_from("<Q", payload, 8)[0]
    u64_9 = struct.unpack_from("<Q", payload, 72)[0]
    if u64_1 != u64_9 + 8 or 80 + u64_9 > len(payload):
        raise CareerSaveError(
            f"Unexpected career_fighter_data JSON header (u64[1]={u64_1}, u64[9]={u64_9})."
        )
    return cfd_raw[: 24 + 80], payload[80 : 80 + u64_9], payload[80 + u64_9 :]


def _rebuild_career_fighter_entry(cfd_raw: bytes, new_json: bytes) -> bytes:
    """Rebuild career_fighter_data.raw with updated internal lengths and EA CRC-64/WE."""
    prefix, _, tail = _extract_fighter_json(cfd_raw)
    ts = struct.unpack_from("<Q", prefix, 8)[0]
    inner_hdr = bytearray(prefix[24:])
    struct.pack_into("<Q", inner_hdr, 8, len(new_json) + 8)
    struct.pack_into("<Q", inner_hdr, 72, len(new_json))
    new_payload = bytes(inner_hdr) + new_json + tail
    crc = ea_crc64(new_payload)
    outer_hdr = struct.pack("<QQQ", len(new_payload) + 8, ts, crc)
    return outer_hdr + new_payload


def _open_database(raw: bytes) -> bytearray:
    try:
        return bytearray(zlib.decompress(raw[32:]))
    except zlib.error as exc:
        raise CareerSaveError(f"Career database is not readable: {exc}") from exc


def _pack_database(raw: bytes, db: bytes) -> bytes:
    payload = raw[24:32] + zlib.compress(db, 6)
    return struct.pack("<I", len(payload) + 8) + raw[4:16] + struct.pack("<Q", ea_crc64(payload)) + payload


def _field_offset(db: bytes, field: str) -> int:
    """Where a value is, found by its table's name and shape; anything unexpected is refused."""
    name, words, fields, index = DB_FIELDS[field]
    found, at = [], db.find(name + bytes(60))
    while at >= 0:  # 34 MB: find() is 100 times faster than a regular expression with a look-behind
        if at == 0 or not re.match(rb"[A-Za-z0-9_.]", db[at - 1 : at]):
            found.append(at)
        at = db.find(name + bytes(60), at + 1)
    if len(found) != 1:
        raise CareerSaveError(f"Table {name.decode()} found {len(found)} times (1 expected).")
    head = db.find(b"BSFT", found[0], found[0] + 400)
    if head < 0:
        raise CareerSaveError(f"Table {name.decode()} has no layout.")
    layout = struct.unpack_from(">8I", db, head)
    if (layout[3], layout[4], layout[5]) != (words, 1, fields):
        raise CareerSaveError(f"Table {name.decode()} has another layout: {layout[3:6]}.")
    return head + 32 + 4 * fields + 4 * index


def inspect_slot(slot_dir: Path | str) -> CareerInspection:
    root = Path(slot_dir).resolve()
    if not root.is_dir():
        raise CareerSaveError(f"Save slot directory does not exist: {root}")
    m = TITLE_RE.search(str(root))
    title_id = m.group(0) if m else "UNKNOWN"
    if title_id not in SUPPORTED_TITLES:
        raise CareerSaveError(
            f"Unsupported or unknown Title ID '{title_id}' (expected {sorted(SUPPORTED_TITLES)})."
        )
    if not (root / "INDEX").is_file() or not (root / "DATA").is_file():
        raise CareerSaveError(f"Missing INDEX or DATA in save slot: {root}")

    entries = _parse_index_and_data(root)
    crc_ok = 0
    crc_total = 0
    fighter_name = "Unknown"
    evo_points = None
    money = None
    wins = None
    losses = None
    has_cfd = False

    for ent in entries:
        if ent.name != "__SaveloadVer" and len(ent.raw_bytes) >= 24:
            stored = struct.unpack_from("<Q", ent.raw_bytes, 16)[0]
            calc = ea_crc64(ent.raw_bytes[24:])
            crc_total += 1
            if stored == calc:
                crc_ok += 1
        if ent.name == "meta_data" and len(ent.raw_bytes) >= 24 + 140:
            md = ent.raw_bytes[24:]
            first = md[5:69].split(b"\x00", 1)[0].decode("utf-8", errors="ignore").strip()
            last = md[69:133].split(b"\x00", 1)[0].decode("utf-8", errors="ignore").strip()
            if first or last:
                fighter_name = f"{first} {last}".strip()
        if ent.name == "career_fighter_data":
            has_cfd = True
            _, jbytes, _ = _extract_fighter_json(ent.raw_bytes)
            jtxt = jbytes.decode("utf-8", errors="ignore")
            if m_w := re.search(r'"Wins"\s*:\s*(\d+)', jtxt):
                wins = int(m_w.group(1))
            if m_l := re.search(r'"Losses"\s*:\s*(\d+)', jtxt):
                losses = int(m_l.group(1))

        if ent.name == "fran_tk_active_data":
            db = _open_database(ent.raw_bytes)
            evo_points = struct.unpack_from(">I", db, _field_offset(db, "evo"))[0] & EVO_BITS
            money = struct.unpack_from(">I", db, _field_offset(db, "money"))[0]

    write_ok = has_cfd and evo_points is not None and crc_total > 0 and crc_ok == crc_total
    return CareerInspection(
        slot_dir=root,
        title_id=title_id,
        fighter_name=fighter_name,
        evo_points=evo_points,
        money=money,
        wins=wins,
        losses=losses,
        entries_count=len(entries),
        crc_verified=crc_ok,
        crc_total=crc_total,
        write_supported=write_ok,
    )


def _edited_mark(slot: Path) -> Path:
    """Beside the slot: the checksum of what the last cheat wrote."""
    return slot.parent / f".{slot.name}.cheat"


def _checksum(slot: Path) -> str:
    return hashlib.sha256((slot / "DATA").read_bytes()).hexdigest()


def backup_slot(slot_dir: Path | str) -> Path:
    info = inspect_slot(slot_dir)
    bak_dir = info.slot_dir.parent / f"{info.slot_dir.name}.bak"
    mark = _edited_mark(info.slot_dir)
    if bak_dir.is_dir() and mark.is_file() and mark.read_text() == _checksum(info.slot_dir):
        return bak_dir  # another cheat on top of one: the backup stays the save without cheats
    tmp_dir = info.slot_dir.parent / f".{info.slot_dir.name}.bak.tmp"
    if tmp_dir.exists():
        shutil.rmtree(tmp_dir)
    shutil.copytree(info.slot_dir, tmp_dir)
    if bak_dir.exists():
        shutil.rmtree(bak_dir)
    tmp_dir.rename(bak_dir)
    return bak_dir


def restore_slot(slot_dir: Path | str) -> Path:
    root = Path(slot_dir).resolve()
    bak_dir = root.parent / f"{root.name}.bak"
    if not bak_dir.is_dir():
        raise CareerSaveError(f"Backup directory not found: {bak_dir}")
    inspect_slot(bak_dir)
    tmp_restore = root.parent / f".{root.name}.restore.tmp"
    if tmp_restore.exists():
        shutil.rmtree(tmp_restore)
    shutil.copytree(bak_dir, tmp_restore)
    if root.exists():
        shutil.rmtree(root)
    tmp_restore.rename(root)
    _edited_mark(root).unlink(missing_ok=True)  # nothing left to undo
    return root


def apply_career_cheat(
    slot_dir: Path | str,
    *,
    offline_confirmed: bool = False,
    set_evo_points: int | None = None,
    add_evo_points: int | None = None,
    set_money: int | None = None,
    max_ratings: bool = False,
) -> dict:
    if not offline_confirmed:
        raise CareerSaveError("Offline Career session not confirmed (--offline required).")
    if set_evo_points is not None and add_evo_points is not None:
        raise CareerSaveError("Specify either set_evo_points or add_evo_points, not both.")
    info = inspect_slot(slot_dir)
    if not info.write_supported or info.evo_points is None:
        raise CareerSaveError(
            f"Slot is not a verified editable CAREERSAVE0 (crc {info.crc_verified}/{info.crc_total})."
        )

    new_evo = info.evo_points
    if set_evo_points is not None:
        new_evo = set_evo_points
    elif add_evo_points is not None:
        new_evo = max(info.evo_points, min(info.evo_points + add_evo_points, MAX_EVO_POINTS))
    if new_evo != info.evo_points and not (0 <= new_evo <= MAX_EVO_POINTS):
        raise CareerSaveError(f"Evolution points out of domain [0, {MAX_EVO_POINTS}]: {new_evo}")

    new_money = info.money if set_money is None else set_money
    if new_money != info.money and not (0 <= new_money <= MAX_MONEY):
        raise CareerSaveError(f"Money out of domain [0, {MAX_MONEY}]: {new_money}")

    bak_dir = backup_slot(info.slot_dir)
    entries = _parse_index_and_data(info.slot_dir)
    modified = False
    for ent in entries:
        if ent.name == "career_fighter_data" and max_ratings:
            _, jbytes, _ = _extract_fighter_json(ent.raw_bytes)
            jtxt_new = re.sub(
                r'("Rating_(?!Placeholder_|CutSusceptibility)[A-Za-z0-9_]+"\s*:\s*)\d+',
                r"\g<1>100",
                jbytes.decode("utf-8"),
            )
            ent.raw_bytes = _rebuild_career_fighter_entry(ent.raw_bytes, jtxt_new.encode("utf-8"))
        if ent.name == "fran_tk_active_data":
            db = _open_database(ent.raw_bytes)
            at = _field_offset(db, "evo")
            word = struct.unpack_from(">I", db, at)[0]
            struct.pack_into(">I", db, at, (word & ~EVO_BITS) | new_evo)
            struct.pack_into(">I", db, _field_offset(db, "money"), new_money)
            ent.raw_bytes = _pack_database(ent.raw_bytes, bytes(db))
            modified = True
    if not modified:
        raise CareerSaveError("fran_tk_active_data entry not found.")

    _write_index_and_data_atomic(info.slot_dir, entries)
    verified = inspect_slot(info.slot_dir)
    if verified.crc_verified != verified.crc_total or (verified.evo_points, verified.money) != (new_evo, new_money):
        restore_slot(info.slot_dir)
        raise CareerSaveError("Post-write CRC/value verification failed; rolled back from .bak.")
    _edited_mark(info.slot_dir).write_text(_checksum(info.slot_dir))
    return {
        "slot_dir": str(verified.slot_dir),
        "fighter_name": verified.fighter_name,
        "old_evo_points": info.evo_points,
        "new_evo_points": verified.evo_points,
        "old_money": info.money,
        "new_money": verified.money,
        "max_ratings_applied": max_ratings,
        "crc_verified": f"{verified.crc_verified}/{verified.crc_total}",
        "backup_dir": str(bak_dir),
    }


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="UFC4MONS Module 15 offline Career save editor (verified CRC-64)")
    ap.add_argument("slot_dir", type=Path, help="Path to CUSA14209 CAREERSAVE0 directory")
    ap.add_argument("--inspect", action="store_true", help="Inspect save slot (read-only)")
    ap.add_argument("--backup", action="store_true", help="Create atomic .bak backup")
    ap.add_argument("--restore", action="store_true", help="Restore slot from .bak backup")
    ap.add_argument("--offline", action="store_true", help="Confirm offline Career mode (required for edits)")
    ap.add_argument("--set-evo", type=int, default=None, help="Set Evolution Points (0..9999)")
    ap.add_argument("--add-evo", type=int, default=None, help="Add Evolution Points")
    ap.add_argument("--set-money", type=int, default=None, help="Set career money (0..50000000)")
    ap.add_argument("--max-ratings", action="store_true", help="Set the Rating_* copies to 100 (the game ignores them)")
    ap.add_argument("--json", action="store_true", help="Output JSON")
    ns = ap.parse_args(argv)
    try:
        if ns.backup:
            bak = backup_slot(ns.slot_dir)
            print(f"OK: backup criado em {bak}")
            return 0
        if ns.restore:
            rest = restore_slot(ns.slot_dir)
            print(f"OK: save restaurado de .bak para {rest}")
            return 0
        if ns.set_evo is not None or ns.add_evo is not None or ns.set_money is not None or ns.max_ratings:
            res = apply_career_cheat(
                ns.slot_dir,
                offline_confirmed=ns.offline,
                set_evo_points=ns.set_evo,
                add_evo_points=ns.add_evo,
                set_money=ns.set_money,
                max_ratings=ns.max_ratings,
            )
            if ns.json:
                print(json.dumps(res, indent=2, ensure_ascii=False))
            else:
                print(
                    f"OK: {res['fighter_name']} Evo {res['old_evo_points']} -> {res['new_evo_points']}, "
                    f"$ {res['old_money']} -> {res['new_money']} "
                    f"(CRC {res['crc_verified']}, backup .bak salvo)"
                )
            return 0
        info = inspect_slot(ns.slot_dir)
        out = {
            "slot_dir": str(info.slot_dir),
            "title_id": info.title_id,
            "fighter_name": info.fighter_name,
            "evo_points": info.evo_points,
            "money": info.money,
            "wins": info.wins,
            "losses": info.losses,
            "entries_count": info.entries_count,
            "crc_verified": f"{info.crc_verified}/{info.crc_total}",
            "write_supported": info.write_supported,
        }
        if ns.json:
            print(json.dumps(out, indent=2, ensure_ascii=False))
        else:
            print(
                f"{info.fighter_name} ({info.title_id}) | Evo={info.evo_points} | ${info.money} | "
                f"W-L={info.wins}-{info.losses} | CRC {info.crc_verified}/{info.crc_total}"
            )
        return 0
    except CareerSaveError as exc:
        print(f"ERRO: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
