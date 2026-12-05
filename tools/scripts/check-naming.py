#!/usr/bin/env python3
"""CI gate for requirements section 19: ASCII lowercase kebab-case paths.

UE-required filenames (Content, DefaultEngine.ini, *.uproject) are explicit
exceptions. Root-level prose documents are not part of the asset graph.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path, PurePath

ROOT = Path(__file__).resolve().parents[2]
SCAN_ROOTS = ("Content", "Source", "Config", "tools")
SKIPPED_DIRS = {
    ".git", ".vs", "Binaries", "Build", "Collections", "DerivedDataCache",
    "Developers", "Intermediate", "Saved", "__pycache__",
}
UE_REQUIRED_NAMES = {
    "Content", "DefaultEditor.ini", "DefaultEngine.ini",
    "DefaultGame.ini", "DefaultInput.ini", "gewushanhe.uproject",
    "gewushanheEditor.Target.cs",
}
SLUG = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
# Requirements 19.3 mandates an uppercase type prefix on assets; 19.1 requires
# the remaining slug to be lowercase kebab-case. 19.7 makes a missing prefix a
# release blocker, so assets are checked against this pattern, not SLUG.
ASSET_SLUG = re.compile(
    r"^(MI|SM|SK|WBP|ABP|BP|DA|DT|NS|APP|EXP|MPC|M|T|L)-[a-z0-9]+(?:-[a-z0-9]+)*$"
)


def component_ok(name: str, is_file: bool) -> bool:
    if name in UE_REQUIRED_NAMES or name == ".gitkeep":
        return True
    if is_file and name.endswith((".Build.cs", ".Target.cs")):
        return bool(SLUG.fullmatch(name.split(".", 1)[0]))
    if is_file and name.endswith((".uasset", ".umap")):
        return bool(ASSET_SLUG.fullmatch(PurePath(name).stem))
    stem = PurePath(name).stem if is_file else name
    return bool(SLUG.fullmatch(stem))


def main() -> int:
    violations: list[str] = []
    for root_name in SCAN_ROOTS:
        scan_root = ROOT / root_name
        if not scan_root.exists():
            continue
        for path in scan_root.rglob("*"):
            relative = path.relative_to(ROOT)
            if any(part in SKIPPED_DIRS for part in relative.parts):
                continue
            if path.is_dir():
                if not component_ok(path.name, False):
                    violations.append(f"directory: {relative.as_posix()}")
                continue
            if not component_ok(path.name, True):
                violations.append(f"file: {relative.as_posix()}")

    if violations:
        print("naming violations (requirements 19.1):")
        for item in violations:
            print(f"  - {item}")
        return 1

    print("naming check passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
