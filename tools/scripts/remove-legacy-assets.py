#!/usr/bin/env python3
"""One-shot migration: delete legacy M_Gws*/SM_Gws*/T_Gws* assets.

All of these assets are regenerated from the build scripts under their
requirement-19.3 names (type prefix + lowercase kebab-case slug). Deleting the
old copies removes naming-gate violations and any stale grass assets that are
no longer referenced after the paving-tile migration.
"""
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
REPORT = PROJECT / "Saved" / "remove-legacy-assets.txt"

LEGACY_ASSETS = [
    # Static meshes
    "/Game/models/environment/SM_GwsEarth",
    "/Game/models/environment/SM_GwsGrassTuft",
    "/Game/models/environment/SM_GwsScrollFabric",
    "/Game/models/environment/SM_GwsScrollRoller",
    # Materials
    "/Game/models/materials/M_GwsGrassBlade",
    "/Game/models/materials/M_GwsGrassGround",
    "/Game/models/materials/M_GwsPavementTile",
    "/Game/models/materials/M_GwsScrollPaper",
    "/Game/models/materials/M_GwsScrollWood",
    "/Game/models/materials/M_GwsAstro_Bench",
    "/Game/models/materials/M_GwsAstro_Chalkboard",
    "/Game/models/materials/M_GwsAstro_Desk",
    "/Game/models/materials/M_GwsAstro_EarthTextured",
    "/Game/models/materials/M_GwsAstro_Ecliptic",
    "/Game/models/materials/M_GwsAstro_Equator",
    "/Game/models/materials/M_GwsAstro_Land",
    "/Game/models/materials/M_GwsAstro_Moon",
    "/Game/models/materials/M_GwsAstro_MoonTextured",
    "/Game/models/materials/M_GwsAstro_Ocean",
    "/Game/models/materials/M_GwsAstro_PlanetEarth",
    "/Game/models/materials/M_GwsAstro_PlanetJupiter",
    "/Game/models/materials/M_GwsAstro_PlanetMars",
    "/Game/models/materials/M_GwsAstro_PlanetMercury",
    "/Game/models/materials/M_GwsAstro_PlanetNeptune",
    "/Game/models/materials/M_GwsAstro_PlanetSaturn",
    "/Game/models/materials/M_GwsAstro_PlanetUranus",
    "/Game/models/materials/M_GwsAstro_PlanetVenus",
    "/Game/models/materials/M_GwsAstro_Subsolar",
    "/Game/models/materials/M_GwsAstro_Sun",
    # Textures
    "/Game/models/textures/T_GwsEarthAlbedo",
    "/Game/models/textures/T_GwsMoonAlbedo",
]


def main():
    sink = []
    deleted = 0
    for path in LEGACY_ASSETS:
        if not unreal.EditorAssetLibrary.does_asset_exist(path):
            sink.append("ABSENT %s" % path)
            continue
        # Redirectors from a prior rename can appear at the old path; delete
        # those too so case-correct regenerated assets are the only ones left.
        if unreal.EditorAssetLibrary.delete_asset(path):
            deleted += 1
            sink.append("DELETED %s" % path)
        else:
            sink.append("FAILED  %s" % path)

    sink.append("TOTAL_DELETED=%d / %d" % (deleted, len(LEGACY_ASSETS)))
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    print("remove-legacy-assets: %s" % sink[-1])
    return 0 if deleted == len(LEGACY_ASSETS) else 1


if __name__ == "__main__":
    raise SystemExit(main())
