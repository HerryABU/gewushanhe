#!/usr/bin/env python3
"""Verify the school + astronomy maps and their shared earth asset."""
import json
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
REPORT = PROJECT / "Saved" / "verify-special-levels.txt"

TAG = "GwsSpecialFiller"
EARTH_MESH = "/Game/models/environment/SM-earth"
EARTH_TEXTURED_MAT = "M-astro-earth-textured"
EARTH_DAYNIGHT_MAT = "M-astro-earth-daynight"
MOON_TEXTURED_MAT = "M-astro-moon-textured"
MPC_PATH = "/Game/models/materials/MPC-astro"
EARTH_TEX = "T-earth-albedo"
MOON_TEX = "T-moon-albedo"
AXIAL_TILT = 23.44
ASTRO_ENTRIES = {"sun-earth", "earth-moon", "solar-system"}
GRATICULE_TAGS = [
    "graticule-equator-", "graticule-tropic-north-", "graticule-tropic-south-",
    "graticule-polar-north-", "graticule-polar-south-",
    "meridian-000-", "meridian-180-", "graticule-title",
]
GRATICULE_MATERIALS = [
    "M-astro-graticule-equator", "M-astro-graticule-tropic",
    "M-astro-graticule-polar", "M-astro-meridian",
]
REVOLUTION_MATERIALS = ["M-astro-subsolar-dot", "M-astro-ecliptic-fill",
                        "M-astro-equator-fill", "M-astro-ground-sky", "M-astro-sun-path"]
MOBILITY_TAGS = [
    "rev-earth", "rev-sun", "rev-subsolar", "rev-direct-ray",
    "rev-graticule-equator-00", "ground-sun", "sun-light",
    "rev-ecliptic-r-fill", "rev-equator-r-fill", "ground-path-12",
]
SHADOW_TAGS = [
    "rev-ecliptic-r-0", "rev-equator-r-0",
    "rev-ecliptic-r-fill", "rev-equator-r-fill",
]
REVOLUTION_TAGS = [
    "rev-sun", "rev-sun-corona", "rev-earth", "rev-subsolar", "rev-direct-ray", "rev-earth-axis",
    "rev-orbit-", "rev-ecliptic-r-", "rev-equator-r-", "rev-ecliptic-r-fill",
    "rev-equator-r-fill", "rev-obliquity",
    "exposure-lock", "rev-ecliptic-r-0",
    "rev-term-", "rev-graticule-equator-", "rev-graticule-tropic-north-",
    "rev-graticule-polar-south-", "rev-meridian-180-",
    "rev-label-equator", "rev-label-tropic-north", "rev-label-polar-south",
    "rev-stage-title",
    "ground-horizon-", "ground-sky", "ground-terrain", "ground-deck", "ground-gnomon", "ground-sun", "ground-shadow",
    "ground-path-00", "ground-path-24",
    "ground-rise-ray", "ground-noon-ray", "ground-set-ray",
    "ground-rise-label", "ground-noon-label", "ground-set-label", "ground-readout",
    # Compass: 4 cardinal + 4 intercardinal letters and their radial spokes.
    "ground-dir-north", "ground-dir-east", "ground-dir-south", "ground-dir-west",
    "ground-dir-northeast", "ground-dir-southeast",
    "ground-dir-southwest", "ground-dir-northwest",
    "ground-dir-label-north", "ground-dir-label-east", "ground-dir-label-south",
    "ground-dir-label-west", "ground-dir-label-northeast", "ground-dir-label-southeast",
    "ground-dir-label-southwest", "ground-dir-label-northwest",
    "ground-spoke-north", "ground-spoke-east", "ground-spoke-south", "ground-spoke-west",
]
# entry point -> (required tag fragments, mesh basenames, required material basenames)
REQUIREMENTS = {
    "school": {
        "tags": ["chalkboard", "desk-top-", "lab-bench", "earth-lab", "model-earth", "player-start"],
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Cube"],
        "materials": [EARTH_TEXTURED_MAT],
    },
    "sun-earth": {
        # The map is a single moving revolution stage; no static observation
        # deck and no extra celestial bodies. Everything visible is animated.
        "tags": ["sun-light", "player-start"] + REVOLUTION_TAGS,
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
        "materials": [EARTH_TEXTURED_MAT] + GRATICULE_MATERIALS + REVOLUTION_MATERIALS,
        "tilt_actor": "rev-earth",
        "forbidden_tags": ["sun-arc-", "noon-sun-", "compass-", "subsolar-point",
                           "observer", "horizon-ring-", "season-summer"],
    },
    "earth-moon": {
        "tags": ["shared-earth", "moon-phase-", "orbit-ray-", "tide",
                 "ecliptic-", "equator-", "earth-axis", "obliquity", "player-start"] + GRATICULE_TAGS,
        "meshes": [EARTH_MESH.rsplit("/", 1)[1], "Sphere"],
        "materials": [EARTH_TEXTURED_MAT, MOON_TEXTURED_MAT] + GRATICULE_MATERIALS,
        "tilt_actor": "shared-earth",
    },
    "solar-system": {
        "tags": ["planet-mercury", "planet-venus", "planet-earth", "planet-mars",
                 "planet-jupiter", "planet-saturn", "planet-uranus", "planet-neptune",
                 "ecliptic-", "orbit-mercury-", "orbit-neptune-", "kepler", "player-start"],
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

    mpc = unreal.load_asset(MPC_PATH)
    sun_param_ok = False
    if mpc:
        sun_param_ok = any(str(p.get_editor_property("parameter_name")) == "SunDirection"
                           for p in (mpc.get_editor_property("vector_parameters") or []))
    sink.append("%s | material parameter collection %s.SunDirection" % (
        "OK" if sun_param_ok else "FAIL", MPC_PATH))
    all_ok = all_ok and sun_param_ok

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
        world = unreal.EditorLevelLibrary.get_editor_world()
        game_mode = world.get_world_settings().get_editor_property("default_game_mode") if world else None
        game_mode_name = game_mode.get_path_name() if game_mode else ""
        game_mode_ok = ("GwsAstronomyGameMode" in game_mode_name) if entry_id in ASTRO_ENTRIES else True

        tags = set()
        meshes = set()
        materials = set()
        tilt_ok = None
        subsolar_scale = None
        filler = 0
        mobility = {}
        cast_shadow = {}
        for actor in actors:
            try:
                actor_tags = [str(t) for t in actor.get_editor_property("tags")]
            except Exception:  # noqa: BLE001
                actor_tags = []
            for tag in actor_tags:
                tags.add(tag)
                if tag in MOBILITY_TAGS:
                    for prop in ("static_mesh_component", "light_component", "text_render"):
                        try:
                            comp = actor.get_editor_property(prop)
                            if comp:
                                mobility[tag] = str(comp.get_editor_property("mobility"))
                        except Exception:  # noqa: BLE001
                            pass
                if tag in SHADOW_TAGS:
                    try:
                        comp = actor.get_editor_property("static_mesh_component")
                        if comp:
                            cast_shadow[tag] = bool(comp.get_editor_property("cast_shadow"))
                    except Exception:  # noqa: BLE001
                        pass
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
                if "rev-subsolar" in actor_tags:
                    try:
                        subsolar_scale = actor.get_actor_scale3d().x
                    except Exception:  # noqa: BLE001
                        pass
            target_tag = REQUIREMENTS[entry_id].get("tilt_actor")
            if target_tag and target_tag in actor_tags:
                try:
                    rot = actor.get_actor_rotation()
                    # +roll is required: -roll puts the texture's north pole
                    # on -Y while the graticule / C++ PoleAxis assume +Y.
                    tilt_ok = abs(rot.roll - AXIAL_TILT) < 0.01
                except Exception:  # noqa: BLE001
                    tilt_ok = False

        req = REQUIREMENTS[entry_id]
        missing_tags = [frag for frag in req["tags"] if not any(frag in tag for tag in tags)]
        missing_meshes = [name for name in req["meshes"] if name not in meshes]
        missing_materials = [name for name in req["materials"] if name not in materials]
        present_forbidden = [frag for frag in req.get("forbidden_tags", [])
                             if any(frag in tag for tag in tags)]
        tilt_required = "tilt_actor" in req
        mobility_required = entry_id == "sun-earth"
        missing_mobility = ([tag for tag in MOBILITY_TAGS if "MOVABLE" not in mobility.get(tag, "")]
                            if mobility_required else [])
        mobility_ok = not missing_mobility
        shadow_ok = mobility_required and all(tag in cast_shadow and not cast_shadow[tag]
                                              for tag in SHADOW_TAGS)
        subsolar_ok = (not mobility_required
                       or (subsolar_scale is not None and subsolar_scale <= 0.3))
        ok = (filler > 0 and not missing_tags and not missing_meshes and not missing_materials
              and not present_forbidden and mobility_ok
              and (not mobility_required or shadow_ok) and subsolar_ok
              and (not tilt_required or tilt_ok is True) and game_mode_ok)
        all_ok = all_ok and ok

        sink.append("%s | %s [%s] actors=%d filler=%d game_mode=%s" % (
            "OK" if ok else "FAIL", path, entry_id, len(actors), filler,
            game_mode_name.rsplit(".", 1)[-1] or "none"))
        if missing_tags:
            sink.append("  missing tags: %s" % missing_tags)
        if missing_meshes:
            sink.append("  missing meshes: %s" % missing_meshes)
        if missing_materials:
            sink.append("  missing materials: %s" % missing_materials)
        if present_forbidden:
            sink.append("  FORBIDDEN static actors present: %s" % present_forbidden)
        if mobility_required:
            sink.append("  mobility movable=%s missing=%s" % (mobility_ok, missing_mobility))
            sink.append("  reference planes cast_shadow_off=%s values=%s" % (
                shadow_ok, cast_shadow))
            sink.append("  subsolar marker scale=%.3f ok=%s" % (
                subsolar_scale or -1.0, subsolar_ok))
        if tilt_required:
            sink.append("  axial_tilt=%.2fdeg ok=%s" % (AXIAL_TILT, tilt_ok))
        sink.append("  tags=%s" % sorted(t for t in tags if TAG not in t))

    sink.append("ALL_OK=%s" % all_ok)
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
