#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""UFC4MONS Module 23: Release compliance scanner.

Scans an AppDir or release directory to guarantee zero proprietary game files,
user saves/trophies, personal host paths, or credentials leak into distributable packages.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import re
import sys

FORBIDDEN_EXTS = frozenset({".pkg", ".big", ".sfo", ".pfs", ".self", ".sprx", ".prx", ".pup", ".iso"})
FORBIDDEN_NAMES = frozenset({"eboot.bin", "param.sfo", "boot-linked.bin", "content.bin", "link.json"})
FORBIDDEN_DIRS = frozenset({"savedata", "trophies", "measurements", "CUSA14209", "CUSA14204"})
TEXT_EXTS = frozenset({".py", ".sh", ".ini", ".json", ".txt", ".md", ".desktop", ".cfg", ".xml", ".yml", ".yaml"})

PERSONAL_PATH_RE = re.compile(
    r"(/home/[A-Za-z0-9_.-]+/|/Users/[A-Za-z0-9_.-]+/|[A-Za-z]:\\\\Users\\\\|E:\\\\PROJETOS|E:\\\\UFC4MONS_WORK)"
)
SECRET_RE = re.compile(r"(AKIA[0-9A-Z]{16}|ghp_[A-Za-z0-9]{30,}|-----BEGIN (RSA|OPENSSH|EC) PRIVATE KEY-----)")


def scan_tree(root: Path) -> list[str]:
    violations: list[str] = []
    if not root.exists():
        return [f"Target directory does not exist: {root}"]
    for path in sorted(root.rglob("*")):
        rel = path.relative_to(root).as_posix()
        name_low = path.name.lower()
        if path.is_dir():
            if path.name in FORBIDDEN_DIRS:
                violations.append(f"FORBIDDEN_DIR: {rel}")
            continue
        if name_low in FORBIDDEN_NAMES:
            violations.append(f"FORBIDDEN_FILE: {rel}")
        if path.suffix.lower() in FORBIDDEN_EXTS:
            violations.append(f"FORBIDDEN_EXT: {rel}")
        if path.suffix.lower() in TEXT_EXTS and path.stat().st_size <= 2 * 1024 * 1024:
            try:
                text = path.read_text(encoding="utf-8", errors="ignore")
            except OSError:
                continue
            if m := PERSONAL_PATH_RE.search(text):
                violations.append(f"PERSONAL_PATH ({m.group(0)}): {rel}")
            if m := SECRET_RE.search(text):
                violations.append(f"SECRET_PATTERN ({m.group(0)[:12]}...): {rel}")
    return violations


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="UFC4MONS Module 23 release scanner")
    ap.add_argument("target", type=Path, help="AppDir or release directory to scan")
    ns = ap.parse_args(argv)
    violations = scan_tree(ns.target)
    if violations:
        print(f"RELEASE SCANNER FAILED ({len(violations)} violations):")
        for v in violations:
            print(f"  - {v}")
        return 1
    print(f"RELEASE SCANNER PASS: 0 violations in {ns.target}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
