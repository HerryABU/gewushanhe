#!/usr/bin/env python3
"""Verify each entry map has a visible scene (floor, lights, signs, player start)."""
import json
import unreal
from pathlib import Path

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
REPORT = PROJECT / "Saved" / "verify-world-levels.txt"

REQUIRED_MESHES = ("/Engine/BasicShapes/Cube", "/Engine/BasicShapes/Cylinder", "/Engine/BasicShapes/Plane")
FILLER_TAG = "GwsSceneFiller"
# These four maps are verified by verify-special-levels.py instead.
SPECIAL_ENTRY_POINTS = {"school", "sun-earth", "earth-moon", "solar-system"}


def main():
    sink = []
    with MAP_INDEX.open(encoding="utf-8") as handle:
        entries = json.load(handle)["entries"]

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    all_ok = True

    for entry in entries:
        if entry["entry_point_id"] in SPECIAL_ENTRY_POINTS:
            continue
        path = entry["level_asset"]
        level_editor.load_level(path)
        actors = list(actors_sub.get_all_level_actors())
        types = {}
        filler = 0
        mesh_assets = set()
        material_assets = set()
        for actor in actors:
            name = actor.get_class().get_name()
            types[name] = types.get(name, 0) + 1
            try:
                tags = [str(t) for t in actor.get_editor_property("tags")]
            except Exception:  # noqa: BLE001
                tags = []
            if FILLER_TAG in tags:
                filler += 1
            if isinstance(actor, unreal.StaticMeshActor):
                comp = actor.get_editor_property("static_mesh_component")
                mesh = comp.get_editor_property("static_mesh")
                if mesh:
                    mesh_assets.add(mesh.get_path_name())
                mat = comp.get_material(0)
                if mat:
                    material_assets.add(mat.get_path_name())

        has_floor = any(m.endswith("Plane") for m in mesh_assets)
        has_tile_mat = any("M_GwsPavementTile" in m for m in material_assets)
        has_tuft = any("SM_GwsGrassTuft" in m for m in mesh_assets)
        has_sun = types.get("DirectionalLight", 0) > 0
        has_sky = types.get("SkyLight", 0) > 0
        has_sky_sphere = any("Sky_Sphere" in name for name in types)
        has_sign = types.get("TextRenderActor", 0) > 0
        has_start = types.get("PlayerStart", 0) > 0
        ok = (has_floor and has_tile_mat and not has_tuft and has_sun
              and has_sky and has_sky_sphere and has_sign and has_start and filler > 0)
        all_ok = all_ok and ok

        sink.append("%s | %s" % ("OK" if ok else "FAIL", path))
        sink.append("  actors=%d filler=%d floor=%s tilemat=%s tuft=%s sun=%s sky=%s skySphere=%s sign=%s start=%s" % (
            len(actors), filler, has_floor, has_tile_mat, has_tuft, has_sun,
            has_sky, has_sky_sphere, has_sign, has_start))
        sink.append("  types=%s" % dict(sorted(types.items())))
        sink.append("  meshes=%s" % sorted(m.split("/")[-1] for m in mesh_assets))

    sink.append("ALL_OK=%s" % all_ok)
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
