#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""UFC4MONS Module 15: Offline Career Save Inspector, Safe Backup/Restore & Cheats Guard.

Strict safety rules (docs/15_CAREER_CHEATS.md):
- Offline Career mode only; never touches online profiles or trophies.
- Validates Title ID (CUSA14209 / CUSA14204) and EA Saveload container framing (INDEX + DATA + chunklz4).
- Always creates an atomic .bak backup of the affected slot before any write.
- Fails closed on write operations when the 8-byte DATA integrity hash algorithm is not verified,
  preventing silent save corruption.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import json
from pathlib import Path
import re
import shutil
import struct
import sys

SUPPORTED_TITLES = frozenset({"CUSA14209", "CUSA14204"})
TITLE_RE = re.compile(r"CUSA\d{5}")
MAX_EVO_POINTS = 99999
MAX_CAREER_MONEY = 99_999_999


class CareerSaveError(Exception):
    """Raised when a Career save fails validation, backup, or safety checks."""


@dataclass(frozen=True)
class SaveInspection:
    slot_dir: Path
    title_id: str
    index_bytes: int
    data_bytes: int
    entries: list[str]
    has_chunklz4: bool
    has_integrity_hash: bool
    write_supported: bool
    write_block_reason: str


def inspect_slot(slot_dir: Path | str) -> SaveInspection:
    root = Path(slot_dir).resolve()
    if not root.is_dir():
        raise CareerSaveError(f"Save slot directory does not exist: {root}")
    m = TITLE_RE.search(str(root))
    title_id = m.group(0) if m else "UNKNOWN"
    if title_id not in SUPPORTED_TITLES:
        raise CareerSaveError(
            f"Unsupported or unknown Title ID '{title_id}' (expected {sorted(SUPPORTED_TITLES)})."
        )
    idx_p = root / "INDEX"
    data_p = root / "DATA"
    if not idx_p.is_file() or not data_p.is_file():
        raise CareerSaveError(f"Missing INDEX or DATA in save slot: {root}")

    idx_bytes = idx_p.read_bytes()
    data_bytes = data_p.read_bytes()
    entries = sorted(set(m.group().decode("ascii") for m in re.finditer(rb"[A-Za-z0-9_]{5,}", idx_bytes)))
    has_chunklz4 = b"chunklz4" in data_bytes[:4096] or b"chunklz4" in data_bytes
    # EA Saveload DATA blocks begin with: u32 payload_size, u32 type(=8), u64 timestamp, u64 hash
    has_integrity_hash = len(data_bytes) >= 24 and struct.unpack("<I", data_bytes[4:8])[0] == 8

    return SaveInspection(
        slot_dir=root,
        title_id=title_id,
        index_bytes=len(idx_bytes),
        data_bytes=len(data_bytes),
        entries=entries,
        has_chunklz4=has_chunklz4,
        has_integrity_hash=has_integrity_hash,
        write_supported=False,
        write_block_reason=(
            "Blocked (fail-closed per Module 15): EXTRADATA0/DATA uses a 24-byte EA Saveload header "
            "with an 8-byte integrity hash + chunklz4 payload; direct save mutation is disabled until "
            "the exact hash/key algorithm is verified via XERJ to guarantee zero save corruption."
        ),
    )


def backup_slot(slot_dir: Path | str) -> Path:
    info = inspect_slot(slot_dir)
    bak_dir = info.slot_dir.parent / f"{info.slot_dir.name}.bak"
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
    return root


def apply_career_cheat(
    slot_dir: Path | str,
    *,
    offline_confirmed: bool = False,
    evo_points: int | None = None,
    career_money: int | None = None,
) -> dict:
    if not offline_confirmed:
        raise CareerSaveError("Offline Career session not confirmed; cheat action blocked.")
    if evo_points is not None and not (0 <= evo_points <= MAX_EVO_POINTS):
        raise CareerSaveError(f"evo_points out of domain [0, {MAX_EVO_POINTS}]: {evo_points}")
    if career_money is not None and not (0 <= career_money <= MAX_CAREER_MONEY):
        raise CareerSaveError(f"career_money out of domain [0, {MAX_CAREER_MONEY}]: {career_money}")
    info = inspect_slot(slot_dir)
    if not info.write_supported:
        raise CareerSaveError(info.write_block_reason)
    raise CareerSaveError("Unreachable")


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="UFC4MONS Module 15 offline Career save inspector & backup tool")
    ap.add_argument("slot_dir", type=Path, help="Path to CUSA14209 save slot (e.g. .../CUSA14209/EXTRADATA0)")
    ap.add_argument("--inspect", action="store_true", help="Inspect save slot structure (read-only)")
    ap.add_argument("--backup", action="store_true", help="Create atomic .bak backup of the slot")
    ap.add_argument("--restore", action="store_true", help="Restore slot from .bak backup")
    ns = ap.parse_args(argv)
    try:
        if ns.backup:
            bak = backup_slot(ns.slot_dir)
            print(f"OK: backup created at {bak}")
            return 0
        if ns.restore:
            rest = restore_slot(ns.slot_dir)
            print(f"OK: slot restored from .bak to {rest}")
            return 0
        info = inspect_slot(ns.slot_dir)
        print(json.dumps({
            "slot_dir": str(info.slot_dir),
            "title_id": info.title_id,
            "index_bytes": info.index_bytes,
            "data_bytes": info.data_bytes,
            "entries": info.entries,
            "has_chunklz4": info.has_chunklz4,
            "has_integrity_hash": info.has_integrity_hash,
            "write_supported": info.write_supported,
            "write_block_reason": info.write_block_reason,
        }, indent=2))
        return 0
    except CareerSaveError as exc:
        print(f"BLOCKED/ERROR: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
