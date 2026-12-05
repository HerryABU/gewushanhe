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
# entry point -> (required tag fragments in actor tags, required mesh basenames)
REQUIREMENTS = {
    "school": {
        "tags": ["chalkboard", "desk-top-", "lab-bench", "earth-lab", "model-earth", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Cube"],
    },
    "sun-earth": {
        "tags": ["earth", "subsolar-point", "elevation-ray", "horizon", "sun-arc-", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
    },
    "earth-moon": {
        "tags": ["shared-earth", "moon-phase-", "orbit-ray-", "tide", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
    },
    "solar-system": {
        "tags": ["planet-mercury", "planet-venus", "planet-earth", "planet-mars",
                 "planet-jupiter", "planet-saturn", "planet-uranus", "planet-neptune",
                 "kepler", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
    },
}


def main():
    sink = []
    all_ok = True

    earth_asset = unreal.load_asset(EARTH_MESH)
    earth_ok = earth_asset is not None
    sink.append("%s | shared earth asset %s" % ("OK" if earth_ok else "FAIL", EARTH_MESH))
    all_ok = all_ok and earth_ok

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
                mesh = actor.get_editor_property("static_mesh_component").get_editor_property("static_mesh")
                if mesh:
                    meshes.add(mesh.get_path_name().rsplit("/", 1)[1].split(".")[0])

        req = REQUIREMENTS[entry_id]
        missing_tags = [frag for frag in req["tags"] if not any(frag in tag for tag in tags)]
        missing_meshes = [name for name in req["meshes"] if name not in meshes]
        ok = filler > 0 and not missing_tags and not missing_meshes
        all_ok = all_ok and ok

        sink.append("%s | %s [%s] actors=%d filler=%d" % (
            "OK" if ok else "FAIL", path, entry_id, len(actors), filler))
        if missing_tags:
            sink.append("  missing tags: %s" % missing_tags)
        if missing_meshes:
            sink.append("  missing meshes: %s" % missing_meshes)
        sink.append("  tags=%s" % sorted(t for t in tags if TAG not in t))

    sink.append("ALL_OK=%s" % all_ok)
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
