#!/usr/bin/env python3
"""Verify the school + astronomy maps and their shared earth asset."""
import json
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
REPORT = PROJECT / "Saved" / "verify-special-levels.txt"

TAG = "GwsSpecialFiller"
EARTH_MESH = "/Game/models/environment/SM_GwsEarth"
EARTH_TEXTURED_MAT = "M_GwsAstro_EarthTextured"
MOON_TEXTURED_MAT = "M_GwsAstro_MoonTextured"
EARTH_TEX = "T_GwsEarthAlbedo"
MOON_TEX = "T_GwsMoonAlbedo"
AXIAL_TILT = 23.44
# entry point -> (required tag fragments, mesh basenames, required material basenames)
REQUIREMENTS = {
    "school": {
        "tags": ["chalkboard", "desk-top-", "lab-bench", "earth-lab", "model-earth", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Cube"],
        "materials": [EARTH_TEXTURED_MAT],
    },
    "sun-earth": {
        "tags": ["earth", "subsolar-point", "elevation-ray", "horizon", "sun-arc-",
                 "ecliptic-", "equator-", "earth-axis", "obliquity",
                 "horizon-ring-", "compass-north", "rise-ray-summer", "set-ray-winter",
                 "noon-ray-summer", "season-summer", "season-winter", "diurnal-title",
                 "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
        "materials": [EARTH_TEXTURED_MAT],
        "tilt_actor": "earth",
    },
    "earth-moon": {
        "tags": ["shared-earth", "moon-phase-", "orbit-ray-", "tide",
                 "ecliptic-", "equator-", "earth-axis", "obliquity", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
        "materials": [EARTH_TEXTURED_MAT, MOON_TEXTURED_MAT],
        "tilt_actor": "shared-earth",
    },
    "solar-system": {
        "tags": ["planet-mercury", "planet-venus", "planet-earth", "planet-mars",
                 "planet-jupiter", "planet-saturn", "planet-uranus", "planet-neptune",
                 "ecliptic-", "kepler", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
        "materials": [EARTH_TEXTURED_MAT],
        "tilt_actor": "planet-earth",
    },
}


def main():
    sink = []
    all_ok = True

    earth_asset = unreal.load_asset(EARTH_MESH)
    earth_ok = earth_asset is not None
    sink.append("%s | shared earth asset %s" % ("OK" if earth_ok else "FAIL", EARTH_MESH))
    all_ok = all_ok and earth_ok

    for tex_name in (EARTH_TEX, MOON_TEX):
        tex_ok = unreal.load_asset("/Game/models/textures/" + tex_name) is not None
        sink.append("%s | texture %s" % ("OK" if tex_ok else "FAIL", tex_name))
        all_ok = all_ok and tex_ok

    with MAP_INDEX.open(encoding="utf-8") as handle:
        entries = json.load(handle)["entries"]

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    for entry in entries:
        entry_id = entry["entry_point_id"]
        if entry_id not in REQUIREMENTS:
            continue
        path = entry["level_asset"]
        level_editor.load_level(path)
        actors = list(actors_sub.get_all_level_actors())

        tags = set()
        meshes = set()
        materials = set()
        tilt_ok = None
        filler = 0
        for actor in actors:
            try:
                actor_tags = [str(t) for t in actor.get_editor_property("tags")]
            except Exception:  # noqa: BLE001
                actor_tags = []
            for tag in actor_tags:
                tags.add(tag)
            if TAG in actor_tags:
                filler += 1
            if isinstance(actor, unreal.StaticMeshActor):
                comp = actor.get_editor_property("static_mesh_component")
                mesh = comp.get_editor_property("static_mesh")
                if mesh:
                    meshes.add(mesh.get_path_name().rsplit("/", 1)[1].split(".")[0])
                try:
                    material = comp.get_material(0)
                    if material:
                        materials.add(material.get_path_name().rsplit("/", 1)[1].split(".")[0])
                except Exception:  # noqa: BLE001
                    pass
            target_tag = REQUIREMENTS[entry_id].get("tilt_actor")
            if target_tag and target_tag in actor_tags:
                try:
                    rot = actor.get_actor_rotation()
                    tilt_ok = abs(abs(rot.roll) - AXIAL_TILT) < 0.01
                except Exception:  # noqa: BLE001
                    tilt_ok = False

        req = REQUIREMENTS[entry_id]
        missing_tags = [frag for frag in req["tags"] if not any(frag in tag for tag in tags)]
        missing_meshes = [name for name in req["meshes"] if name not in meshes]
        missing_materials = [name for name in req["materials"] if name not in materials]
        tilt_required = "tilt_actor" in req
        ok = (filler > 0 and not missing_tags and not missing_meshes and not missing_materials
              and (not tilt_required or tilt_ok is True))
        all_ok = all_ok and ok

        sink.append("%s | %s [%s] actors=%d filler=%d" % (
            "OK" if ok else "FAIL", path, entry_id, len(actors), filler))
        if missing_tags:
            sink.append("  missing tags: %s" % missing_tags)
        if missing_meshes:
            sink.append("  missing meshes: %s" % missing_meshes)
        if missing_materials:
            sink.append("  missing materials: %s" % missing_materials)
        if tilt_required:
            sink.append("  axial_tilt=%.2fdeg ok=%s" % (AXIAL_TILT, tilt_ok))
        sink.append("  tags=%s" % sorted(t for t in tags if TAG not in t))

    sink.append("ALL_OK=%s" % all_ok)
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
