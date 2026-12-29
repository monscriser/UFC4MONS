# SPDX-License-Identifier: GPL-2.0-or-later
"""UFC4MONS Module 13: safe PS4 PKG validator, planner, transactional integrator & folder importer.

Strict policy (docs/13_PKG_INSTALLER.md):
- Never bypasses protection/DRM/licensing and never ships keys, games or DLC.
- Validates PS4 PKG header (\x7fCNT), Content ID, Title ID, region consistency and disk space.
- Imports already-extracted folders in-place without duplicating files.
- Blocks path traversal (..) and symlink escapes; uses transactional journal + rollback.
- Never deletes original PKG(s) unless explicitly authorized AND only after verified commit.
"""
from __future__ import annotations

from dataclasses import dataclass, field
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import struct
from typing import Iterable, Sequence

PKG_MAGIC = b"\x7fCNT"
SUPPORTED_UFC4_TITLES = frozenset({"CUSA14209", "CUSA14204"})
TITLE_ID_RE = re.compile(r"CUSA\d{5}")
ROLE_ORDER = {"base": 0, "update": 1, "dlc": 2}


class PkgInstallerError(Exception):
    """Raised when a PKG or installation plan fails safety or integrity validation."""


@dataclass(frozen=True)
class PkgInfo:
    path: Path
    size: int
    content_id: str
    title_id: str
    role: str  # "base" | "update" | "dlc" | "unknown"
    content_type: int
    flags: int


@dataclass
class InstallPlan:
    title_id: str
    packages: list[PkgInfo]
    total_pkg_bytes: int
    required_free_bytes: int
    available_free_bytes: int
    target_dir: Path
    warnings: list[str] = field(default_factory=list)


def _ensure_no_symlink(path: Path) -> None:
    info = path.lstat()
    if stat.S_ISLNK(info.st_mode) or (getattr(info, "st_file_attributes", 0) & 0x400):
        raise PkgInstallerError(f"Symlink/reparse point blocked: {path}")


def _classify_role(content_type: int, filename: str) -> str:
    # PS4 PKG content_type values: 0x1A = GD (Game Data / Base), 0x1B = AC (Additional Content / DLC),
    # 0x1E = DP (Delta Patch / Update). Also allow clear filename hints for synthetic/unencrypted packages.
    if content_type == 0x1A:
        return "base"
    if content_type == 0x1E:
        return "update"
    if content_type == 0x1B:
        return "dlc"
    low = filename.lower()
    if "patch" in low or "update" in low or "v28" in low:
        return "update"
    if "dlc" in low:
        return "dlc"
    if "base" in low or "app" in low:
        return "base"
    return "unknown"


def parse_pkg_header(pkg_path: Path | str) -> PkgInfo:
    p = Path(pkg_path)
    if not p.exists():
        raise PkgInstallerError(f"PKG not found: {p}")
    _ensure_no_symlink(p)
    if not p.is_file():
        raise PkgInstallerError(f"PKG is not a regular file: {p}")
    size = p.stat().st_size
    if size < 0x100:
        raise PkgInstallerError(f"PKG too small ({size} bytes): {p.name}")
    with p.open("rb") as f:
        hdr = f.read(0x100)
    if hdr[:4] != PKG_MAGIC:
        raise PkgInstallerError(f"Invalid PS4 PKG magic (expected \\x7fCNT): {p.name}")
    flags = struct.unpack(">I", hdr[0x04:0x08])[0]
    content_type = struct.unpack(">I", hdr[0x74:0x78])[0]
    raw_cid = hdr[0x40:0x64].split(b"\x00", 1)[0].decode("ascii", errors="ignore").strip()
    m = TITLE_ID_RE.search(raw_cid)
    if not m:
        raise PkgInstallerError(f"Missing or invalid Title ID in Content ID '{raw_cid}': {p.name}")
    title_id = m.group(0)
    role = _classify_role(content_type, p.name)
    return PkgInfo(
        path=p.resolve(),
        size=size,
        content_id=raw_cid,
        title_id=title_id,
        role=role,
        content_type=content_type,
        flags=flags,
    )


def plan_installation(
    pkg_paths: Sequence[Path | str],
    target_dir: Path | str,
    allowed_title_ids: Iterable[str] = SUPPORTED_UFC4_TITLES,
    free_bytes_override: int | None = None,
) -> InstallPlan:
    if not pkg_paths:
        raise PkgInstallerError("No PKG files selected.")
    allowed = set(allowed_title_ids)
    infos = [parse_pkg_header(p) for p in pkg_paths]
    titles = {info.title_id for info in infos}
    if len(titles) > 1:
        raise PkgInstallerError(f"Mixed Title IDs / regions are not allowed: {sorted(titles)}")
    title_id = next(iter(titles))
    if allowed and title_id not in allowed:
        raise PkgInstallerError(
            f"Unsupported Title ID '{title_id}' (expected one of {sorted(allowed)})."
        )
    unknowns = [i.path.name for i in infos if i.role == "unknown"]
    if unknowns:
        raise PkgInstallerError(f"Unrecognized PKG role (base/update/DLC): {unknowns}")

    ordered = sorted(infos, key=lambda i: (ROLE_ORDER[i.role], i.path.name))
    total_bytes = sum(i.size for i in ordered)
    # Require 1.15x staging headroom to guarantee safe transactional commit without ENOSPC.
    required_bytes = int(total_bytes * 1.15)
    tdir = Path(target_dir).resolve()
    probe_dir = tdir if tdir.exists() else tdir.parent
    while not probe_dir.exists() and probe_dir.parent != probe_dir:
        probe_dir = probe_dir.parent
    avail = free_bytes_override if free_bytes_override is not None else shutil.disk_usage(probe_dir).free
    if avail < required_bytes:
        raise PkgInstallerError(
            f"Insufficient free space: need {required_bytes} bytes, available {avail} bytes."
        )
    return InstallPlan(
        title_id=title_id,
        packages=ordered,
        total_pkg_bytes=total_bytes,
        required_free_bytes=required_bytes,
        available_free_bytes=avail,
        target_dir=tdir,
    )


def import_extracted_folder(folder: Path | str) -> dict:
    """Validate an already-extracted game folder in-place (zero file duplication)."""
    root = Path(folder)
    if not root.exists() or not root.is_dir():
        raise PkgInstallerError(f"Game folder does not exist: {root}")
    _ensure_no_symlink(root)
    eboot = root / "eboot.bin"
    sfo = root / "sce_sys" / "param.sfo"
    if not eboot.is_file():
        raise PkgInstallerError(f"Missing eboot.bin in {root}")
    _ensure_no_symlink(eboot)
    if not sfo.is_file():
        raise PkgInstallerError(f"Missing sce_sys/param.sfo in {root}")
    _ensure_no_symlink(sfo)
    m = TITLE_ID_RE.search(str(root))
    title_id = m.group(0) if m else "UNKNOWN"
    return {
        "mode": "in_place_import",
        "copied_files": 0,
        "path": str(root.resolve()),
        "title_id": title_id,
        "eboot_size": eboot.stat().st_size,
    }


def validate_relative_member(member: str, dest_root: Path) -> Path:
    """Block absolute paths, drive letters, NUL bytes, and '..' path traversal."""
    if not member or "\x00" in member:
        raise PkgInstallerError(f"Invalid member path: {member!r}")
    norm = member.replace("\\", "/")
    if norm.startswith("/") or re.match(r"^[A-Za-z]:", norm):
        raise PkgInstallerError(f"Absolute member path blocked: {member!r}")
    parts = [part for part in norm.split("/") if part not in ("", ".")]
    if any(part == ".." for part in parts):
        raise PkgInstallerError(f"Path traversal blocked: {member!r}")
    resolved_root = dest_root.resolve()
    candidate = (resolved_root / Path(*parts)).resolve()
    if candidate != resolved_root and resolved_root not in candidate.parents:
        raise PkgInstallerError(f"Destination escape blocked: {member!r}")
    return candidate


def _sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while chunk := f.read(1024 * 1024):
            h.update(chunk)
    return h.hexdigest()


def apply_staged_directory(
    staging_dir: Path | str,
    target_dir: Path | str,
    *,
    pkg_files_to_delete: Sequence[Path | str] = (),
    delete_after_success: bool = False,
    fail_after_n_files: int | None = None,
) -> dict:
    """Transactionally integrate validated files from staging_dir into target_dir.

    Backs up any overwritten target files into a temporary rollback folder; on any error,
    restores target_dir cleanly and preserves all original PKG files.
    """
    src_root = Path(staging_dir).resolve()
    dst_root = Path(target_dir).resolve()
    if not src_root.is_dir():
        raise PkgInstallerError(f"Staging directory missing: {src_root}")
    _ensure_no_symlink(src_root)
    dst_root.mkdir(parents=True, exist_ok=True)
    _ensure_no_symlink(dst_root)

    # Phase 1: walk & validate EVERY entry before modifying target_dir
    staged_files: list[tuple[Path, str, Path]] = []
    for cur_dir, dirs, files in os.walk(src_root, followlinks=False):
        cur_p = Path(cur_dir)
        _ensure_no_symlink(cur_p)
        for d in dirs:
            _ensure_no_symlink(cur_p / d)
        for fn in sorted(files):
            fp = cur_p / fn
            _ensure_no_symlink(fp)
            if not fp.is_file():
                raise PkgInstallerError(f"Non-regular file in staging: {fp}")
            rel = fp.relative_to(src_root).as_posix()
            dst_p = validate_relative_member(rel, dst_root)
            staged_files.append((fp, rel, dst_p))

    tx_dir = dst_root.parent / f".ufc4_pkg_tx_{os.getpid()}"
    backup_dir = tx_dir / "backup"
    journal_path = tx_dir / "journal.json"
    backup_dir.mkdir(parents=True, exist_ok=True)

    created: list[Path] = []
    overwritten: list[tuple[Path, Path]] = []
    manifest: dict[str, str] = {}

    try:
        for idx, (src_p, rel, dst_p) in enumerate(staged_files):
            if fail_after_n_files is not None and idx >= fail_after_n_files:
                raise RuntimeError("Simulated interruption during transactional apply")
            dst_p.parent.mkdir(parents=True, exist_ok=True)
            if dst_p.exists():
                _ensure_no_symlink(dst_p)
                bak_p = backup_dir / rel
                bak_p.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(dst_p, bak_p)
                overwritten.append((dst_p, bak_p))
            else:
                created.append(dst_p)
            shutil.copy2(src_p, dst_p)
            manifest[rel] = _sha256(dst_p)

        # Verify committed hashes match staging
        for src_p, rel, dst_p in staged_files:
            if manifest[rel] != _sha256(src_p):
                raise PkgInstallerError(f"Post-copy integrity mismatch for {rel}")

        journal_path.write_text(
            json.dumps({"status": "committed", "files": manifest}, indent=2),
            encoding="utf-8",
        )
    except Exception:
        # Rollback: remove newly created files and restore overwritten backups
        for p in reversed(created):
            if p.exists():
                p.unlink()
        for dst_p, bak_p in reversed(overwritten):
            if bak_p.exists():
                shutil.copy2(bak_p, dst_p)
        shutil.rmtree(tx_dir, ignore_errors=True)
        raise

    shutil.rmtree(tx_dir, ignore_errors=True)

    deleted_pkgs: list[str] = []
    if delete_after_success:
        for pkg in pkg_files_to_delete:
            pp = Path(pkg)
            if pp.exists() and pp.is_file() and not pp.is_symlink():
                pp.unlink()
                deleted_pkgs.append(str(pp))

    return {
        "committed_files": len(staged_files),
        "deleted_pkgs": deleted_pkgs,
    }


def main(argv: Sequence[str] | None = None) -> int:
    import argparse
    import sys

    ap = argparse.ArgumentParser(description="UFC4MONS Module 13 safe PS4 PKG validator & folder importer")
    ap.add_argument("--validate", nargs="+", metavar="PKG", help="Validate PS4 PKG header(s) and plan installation (read-only, never deletes PKGs)")
    ap.add_argument("--target", default=".", help="Target installation directory for space check")
    ap.add_argument("--import-folder", metavar="DIR", help="Validate an already-extracted PS4 game folder in-place (zero duplication)")
    ap.add_argument("--json", action="store_true", help="Output JSON")
    ns = ap.parse_args(argv)

    try:
        if ns.import_folder:
            res = import_extracted_folder(ns.import_folder)
            if ns.json:
                print(json.dumps(res, ensure_ascii=False))
            else:
                print(f"OK: {res['title_id']} validado in-place ({res['eboot_size'] // (1024*1024)} MiB eboot.bin, 0 copias)")
            return 0
        if ns.validate:
            plan = plan_installation(ns.validate, ns.target)
            summary = {
                "title_id": plan.title_id,
                "packages": [
                    {"name": p.path.name, "role": p.role, "content_id": p.content_id, "size": p.size}
                    for p in plan.packages
                ],
                "total_pkg_bytes": plan.total_pkg_bytes,
                "required_free_bytes": plan.required_free_bytes,
                "available_free_bytes": plan.available_free_bytes,
            }
            if ns.json:
                print(json.dumps(summary, ensure_ascii=False))
            else:
                roles = ", ".join(f"{p.role}:{p.path.name}" for p in plan.packages)
                gb = plan.total_pkg_bytes / (1024 ** 3)
                print(f"OK: {plan.title_id} ({len(plan.packages)} PKG, {gb:.2f} GiB) [{roles}] - espaco OK, PKGs preservados")
            return 0
        ap.print_help(sys.stderr)
        return 2
    except PkgInstallerError as exc:
        if ns.json:
            print(json.dumps({"error": str(exc)}, ensure_ascii=False))
        else:
            print(f"ERRO: {exc}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
