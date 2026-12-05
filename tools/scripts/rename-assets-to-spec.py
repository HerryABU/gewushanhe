#!/usr/bin/env python3
"""Rename levels and the PoC mesh to requirement-19.3 asset names.

19.3 mandates a `L-` prefix for Level assets and `SM-` for StaticMesh, and
19.7 makes a missing prefix a release blocker. Directory slugs stay unchanged
(19.1 "slug as ID"), only the asset file name gains the required prefix.

Runs inside UnrealEditor-Cmd so references are fixed up and redirectors can be
removed, per 19.6.
"""
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
REPORT = PROJECT / "Saved" / "rename-assets-to-spec.txt"

W = "/Game/world"
G = "/Game/geo/astronomy"
RENAMES = [
    (f"{W}/outer-world/sites/entry/entry", f"{W}/outer-world/sites/entry/L-entry"),
    (f"{W}/outer-world/sites/school/school", f"{W}/outer-world/sites/school/L-school"),
    (f"{W}/lower-world/asia/bamboo-forest/valley-stream/valley-stream",
     f"{W}/lower-world/asia/bamboo-forest/valley-stream/L-valley-stream"),
    (f"{W}/middle-world/workshop-city/old-town/old-town",
     f"{W}/middle-world/workshop-city/old-town/L-old-town"),
    (f"{W}/middle-world/workshop-city/lab/physics/physics",
     f"{W}/middle-world/workshop-city/lab/physics/L-physics"),
    (f"{W}/middle-world/workshop-city/lab/chemistry/chemistry",
     f"{W}/middle-world/workshop-city/lab/chemistry/L-chemistry"),
    (f"{W}/middle-world/archive-city/old-town/old-town",
     f"{W}/middle-world/archive-city/old-town/L-old-town"),
    (f"{W}/upper-world/poetry-city/hall-of-poetry/hall-of-poetry",
     f"{W}/upper-world/poetry-city/hall-of-poetry/L-hall-of-poetry"),
    (f"{G}/sun-earth/sun-earth", f"{G}/sun-earth/L-sun-earth"),
    (f"{G}/earth-moon/earth-moon", f"{G}/earth-moon/L-earth-moon"),
    (f"{G}/solar-system/solar-system", f"{G}/solar-system/L-solar-system"),
    ("/Game/models/lab/instruments/resistor-box",
     "/Game/models/lab/instruments/SM-resistor-box"),
]


def main():
    sink = []
    lib = unreal.EditorAssetLibrary
    renamed = 0
    for old, new in RENAMES:
        if not lib.does_asset_exist(old):
            sink.append("SKIP old absent: %s" % old)
            continue
        if lib.does_asset_exist(new):
            sink.append("SKIP new exists: %s" % new)
            continue
        if not lib.rename_asset(old, new):
            sink.append("FAILED rename: %s -> %s" % (old, new))
            continue
        renamed += 1
        sink.append("RENAMED %s -> %s" % (old, new))
        # 19.6: redirectors must be repaired and removed. These levels are
        # referenced by string paths in JSON/ini, not by UE hard references,
        # so the redirector at the old path can be deleted directly.
        if lib.does_asset_exist(old):
            asset = unreal.load_asset(old)
            cls = asset.get_class().get_name() if asset else "?"
            if "Redirector" in cls:
                lib.delete_asset(old)
                sink.append("  removed redirector %s" % old)
            else:
                sink.append("  old path remains as %s: %s" % (cls, old))
    sink.append("TOTAL_RENAMED=%d / %d" % (renamed, len(RENAMES)))
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    print("rename-assets-to-spec: %s" % sink[-1])
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
