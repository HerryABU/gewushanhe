#!/usr/bin/env python3
"""Finalize requirement-19.3 asset rename: entry level + delete stale copies.

`rename_asset` on this UE build copies to the new path but leaves the original
asset at the old path. This script removes those stale copies and renames the
entry level (now unlocked via a temporary GameDefaultMap change).
"""
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
REPORT = PROJECT / "Saved" / "finalize-asset-rename.txt"

W = "/Game/world"
G = "/Game/geo/astronomy"
ENTRY_OLD = f"{W}/outer-world/sites/entry/entry"
ENTRY_NEW = f"{W}/outer-world/sites/entry/L-entry"

STALE_LEVELS = [
    f"{W}/outer-world/sites/school/school",
    f"{W}/lower-world/asia/bamboo-forest/valley-stream/valley-stream",
    f"{W}/middle-world/workshop-city/old-town/old-town",
    f"{W}/middle-world/workshop-city/lab/physics/physics",
    f"{W}/middle-world/workshop-city/lab/chemistry/chemistry",
    f"{W}/middle-world/archive-city/old-town/old-town",
    f"{W}/upper-world/poetry-city/hall-of-poetry/hall-of-poetry",
    f"{G}/sun-earth/sun-earth",
    f"{G}/earth-moon/earth-moon",
    f"{G}/solar-system/solar-system",
]
STALE_MESH = "/Game/models/lab/instruments/resistor-box"


def main():
    sink = []
    lib = unreal.EditorAssetLibrary

    # Rename the entry level (unlocked because GameDefaultMap now points elsewhere).
    if lib.does_asset_exist(ENTRY_OLD) and not lib.does_asset_exist(ENTRY_NEW):
        if lib.rename_asset(ENTRY_OLD, ENTRY_NEW):
            sink.append("RENAMED %s -> %s" % (ENTRY_OLD, ENTRY_NEW))
        else:
            sink.append("FAILED rename entry level")
    elif lib.does_asset_exist(ENTRY_NEW):
        sink.append("SKIP entry: new path already exists")

    # Delete stale copies left by rename_asset at the old paths.
    stale = STALE_LEVELS + [STALE_MESH]
    if lib.does_asset_exist(ENTRY_OLD) and lib.does_asset_exist(ENTRY_NEW):
        stale.append(ENTRY_OLD)
    deleted = 0
    for path in stale:
        if not lib.does_asset_exist(path):
            sink.append("ABSENT %s" % path)
            continue
        if lib.delete_asset(path):
            deleted += 1
            sink.append("DELETED %s" % path)
        else:
            sink.append("FAILED delete %s" % path)

    sink.append("TOTAL_DELETED=%d / %d" % (deleted, len(stale)))
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    print("finalize-asset-rename: %s" % sink[-1])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
