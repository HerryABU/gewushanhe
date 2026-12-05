#!/usr/bin/env python3
"""Fill every entry map with a visible, less barren scene.

Level assets created by create-entry-maps.py contain only a Brush. This script
adds a grass ground, scattered grass tufts, a sky sphere, lights, fog, gate
markers, signs and a player start, driven by entry-pages.json.

Grass material/asset generation uses UE-native APIs (MaterialEditingLibrary and
Geometry Scripting), so no external modelling tool is required.

Run with UnrealEditor-Cmd -run=pythonscript, in a separate process from map
creation. Idempotent: removes previously spawned Gws filler actors and reuses
shared generated assets.
"""
import json
import random
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
PAGES = PROJECT / "Content" / "world" / "world-registry" / "entry-pages.json"
REPORT = PROJECT / "Saved" / "fill-world-levels.txt"

TAG = "GwsSceneFiller"
GRASS_TAG = "GwsGrass"
SKY_TAG = "GwsSky"
CUBE = "/Engine/BasicShapes/Cube"
CYLINDER = "/Engine/BasicShapes/Cylinder"
PLANE = "/Engine/BasicShapes/Plane"
CONE = "/Engine/BasicShapes/Cone"

GROUND_MAT_PATH = "/Game/models/materials/M_GwsGrassGround"
BLADE_MAT_PATH = "/Game/models/materials/M_GwsGrassBlade"
TUFT_MESH_PATH = "/Game/models/environment/SM_GwsGrassTuft"
SKY_CLASS_PATH = "/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C"

# Linear colour values: darker ground, slightly brighter blades.
GROUND_COLOR = unreal.LinearColor(0.055, 0.19, 0.045, 1.0)
BLADE_COLOR = unreal.LinearColor(0.12, 0.36, 0.075, 1.0)

FALLBACK_TITLE = {
    "outer-world": "WAI WORLD / ENTRY",
    "lower-world": "LOWER WORLD / VALLEY",
    "middle-world": "MIDDLE WORLD",
    "upper-world": "UPPER WORLD",
}


def log(line, sink):
    sink.append(str(line))
    unreal.log(str(line))


def world_key(entry):
    return (entry["world_id"], entry["entry_point_id"])


def load_pages():
    with PAGES.open(encoding="utf-8") as handle:
        data = json.load(handle)
    return {
        (page["world_id"], page["entry_point_id"]): page
        for page in data["pages"]
    }


def clear_filler(subsystem, sink):
    removed = 0
    for actor in list(subsystem.get_all_level_actors()):
        try:
            tags = [str(tag) for tag in actor.get_editor_property("tags")]
        except Exception:  # noqa: BLE001
            tags = []
        if TAG in tags:
            subsystem.destroy_actor(actor)
            removed += 1
    if removed:
        log("  removed %d old filler actors" % removed, sink)
    return removed


def make_material(path, color, roughness, sink):
    """Create a simple constant-colour material once and reuse it."""
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    unreal.EditorAssetLibrary.make_directory(path.rsplit("/", 1)[0])
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    name = path.rsplit("/", 1)[1]
    mat = tools.create_asset(name, path.rsplit("/", 1)[0], unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        log("  FAILED to create material %s" % path, sink)
        return None

    lib = unreal.MaterialEditingLibrary
    colour_node = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -420, -80)
    colour_node.set_editor_property("constant", color)
    connected = False
    for pin in ("", "RGB"):
        try:
            lib.connect_material_property(colour_node, pin, unreal.MaterialProperty.MP_BASE_COLOR)
            connected = True
            break
        except Exception:  # noqa: BLE001
            continue
    if not connected:
        log("  colour pin not connected for %s" % path, sink)

    rough_node = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -420, 140)
    rough_node.set_editor_property("r", roughness)
    try:
        lib.connect_material_property(rough_node, "", unreal.MaterialProperty.MP_ROUGHNESS)
    except Exception as exc:  # noqa: BLE001
        log("  roughness skipped for %s: %s" % (path, exc), sink)

    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)
    log("  generated material %s" % path, sink)
    return mat


def make_grass_tuft(sink):
    """Three crossed thin boxes form a low-poly grass tuft (Geometry Scripting)."""
    if unreal.EditorAssetLibrary.does_asset_exist(TUFT_MESH_PATH):
        return unreal.load_asset(TUFT_MESH_PATH)

    dynamic_mesh = unreal.DynamicMesh()
    options = unreal.GeometryScriptPrimitiveOptions()
    origin = unreal.GeometryScriptPrimitiveOriginMode.BASE
    for angle in (0.0, 60.0, 120.0):
        transform = unreal.Transform(
            rotation=unreal.Rotator(0.0, 0.0, angle),
            location=unreal.Vector(0.0, 0.0, 0.0),
            scale=unreal.Vector(1.0, 1.0, 1.0),
        )
        unreal.GeometryScript_Primitives.append_box(
            dynamic_mesh, options, transform,
            dimension_x=4.0, dimension_y=34.0, dimension_z=88.0,
            steps_x=0, steps_y=0, steps_z=0, origin=origin,
        )

    asset, outcome = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        dynamic_mesh,
        TUFT_MESH_PATH,
        unreal.GeometryScriptCreateNewStaticMeshAssetOptions(),
    )
    if not asset or outcome != unreal.GeometryScriptOutcomePins.SUCCESS:
        log("  FAILED to generate grass tuft: %s" % outcome, sink)
        return None
    unreal.EditorAssetLibrary.save_asset(TUFT_MESH_PATH)
    log("  generated grass tuft %s" % TUFT_MESH_PATH, sink)
    return asset


def spawn_mesh(subsystem, mesh_path, location, scale, tag, sink, rotation=None, material=None):
    mesh = unreal.load_asset(mesh_path)
    if not mesh:
        log("  MISSING mesh %s" % mesh_path, sink)
        return None
    actor = subsystem.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*location))
    if not actor:
        log("  FAILED to spawn mesh %s" % mesh_path, sink)
        return None
    comp = actor.get_editor_property("static_mesh_component")
    comp.set_static_mesh(mesh)
    if material:
        comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    if rotation is not None:
        actor.set_actor_rotation(unreal.Rotator(*rotation), False)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def spawn_light(subsystem, light_class, location, rotation, tag, sink, intensity=None):
    actor = subsystem.spawn_actor_from_class(light_class, unreal.Vector(*location))
    if not actor:
        log("  FAILED to spawn %s" % light_class.__name__, sink)
        return None
    actor.set_actor_rotation(unreal.Rotator(*rotation), False)
    if intensity is not None:
        try:
            comp_key = "directional_light_component" if light_class is unreal.DirectionalLight else "light_component"
            comp = actor.get_editor_property(comp_key)
            comp.set_editor_property("intensity", intensity)
        except Exception as exc:  # noqa: BLE001
            log("  intensity set skipped: %s" % exc, sink)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def spawn_sign(subsystem, text, location, tag, sink, size=42.0):
    actor = subsystem.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(*location))
    if not actor:
        log("  FAILED to spawn TextRenderActor", sink)
        return None
    try:
        comp = actor.get_editor_property("text_render")
        comp.set_text(unreal.Text(text))
        comp.set_editor_property("world_size", size)
        comp.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    except Exception as exc:  # noqa: BLE001
        log("  text setup skipped: %s" % exc, sink)
    actor.set_actor_rotation(unreal.Rotator(0, 0, 90), False)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def spawn_grass(subsystem, mesh, material, seed, count, sink):
    """Deterministic scatter, avoiding the arrival dais, gate and card row."""
    rng = random.Random(seed)
    placed = 0
    attempts = 0
    while placed < count and attempts < count * 6:
        attempts += 1
        x = rng.uniform(-2400.0, 2400.0)
        y = rng.uniform(-2400.0, 2400.0)
        if abs(x) < 680.0 and -1050.0 < y < 950.0:
            continue
        scale = rng.uniform(0.65, 1.55)
        spawn_mesh(
            subsystem, TUFT_MESH_PATH,
            (x, y, 0.0), (scale, scale, scale),
            GRASS_TAG, sink,
            rotation=(0.0, 0.0, rng.uniform(0.0, 360.0)),
            material=material,
        )
        placed += 1
    log("  scattered %d grass tufts" % placed, sink)
    return placed


def spawn_sky(subsystem, sun, sink):
    sky_class = unreal.load_object(None, SKY_CLASS_PATH)
    if not sky_class:
        log("  MISSING sky class %s" % SKY_CLASS_PATH, sink)
        return None
    sky = subsystem.spawn_actor_from_class(sky_class, unreal.Vector(0.0, 0.0, 0.0))
    if not sky:
        log("  FAILED to spawn sky sphere", sink)
        return None
    sky.set_actor_scale3d(unreal.Vector(100.0, 100.0, 100.0))
    if sun:
        try:
            sky.set_editor_property("Directional Light Actor", sun)
        except Exception as exc:  # noqa: BLE001
            log("  sky sun link skipped: %s" % exc, sink)
    for method in ("refresh_material", "update_sun_direction"):
        try:
            getattr(sky, method)()
        except Exception:  # noqa: BLE001
            pass
    sky.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(SKY_TAG)])
    log("  spawned sky sphere", sink)
    return sky


def fill_level(asset_path, page, grass_mat, blade_mat, tuft_mesh, sink):
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_editor.load_level(asset_path)
    clear_filler(subsystem, sink)

    world_id = page["world_id"] if page else "unknown"
    entry_id = page["entry_point_id"] if page else "unknown"
    is_middle = world_id == "middle-world"

    # Ground: broad grass plane; the dais and gate still mark the arrival point.
    spawn_mesh(subsystem, PLANE, (0, 0, 0), (60, 60, 1), "floor", sink, material=grass_mat)
    grass_count = 130 if is_middle else 90
    spawn_grass(
        subsystem, tuft_mesh, blade_mat,
        seed=sum(ord(ch) for ch in asset_path),
        count=grass_count, sink=sink,
    )

    spawn_mesh(subsystem, CYLINDER, (0, 0, 30), (6, 6, 0.6), "dais", sink)
    spawn_mesh(subsystem, CUBE, (0, 0, 140), (1.2, 1.2, 2.4), "pillar", sink, rotation=(0, 0, 0))

    # World-gate arch.
    for idx, x in enumerate((-360, 360)):
        spawn_mesh(subsystem, CUBE, (x, 260, 220), (1.0, 1.0, 4.4), "gate-post-%d" % idx, sink)
    spawn_mesh(subsystem, CUBE, (0, 260, 470), (7.4, 1.0, 0.8), "gate-lintel", sink)

    # Signage: ASCII slug only (TextRender default font has no CJK glyphs).
    if page:
        title = "%s / %s" % (page["page_id"], page["entry_point_id"])
        subtitle = "%s :: %s" % (world_id, page["subtitle"])
    else:
        title = FALLBACK_TITLE.get(world_id, world_id)
        subtitle = world_id
    spawn_sign(subsystem, title, (0, -120, 300), "sign-title", sink, size=46)
    spawn_sign(subsystem, subtitle, (0, -120, 210), "sign-subtitle", sink, size=20)

    if page:
        count = min(len(page.get("cards", [])), 8)
        spacing = 260 if is_middle else 320
        start_x = -(count - 1) * spacing / 2.0 if count else 0.0
        for idx, card in enumerate(page.get("cards", [])[:count]):
            x = start_x + idx * spacing
            spawn_mesh(subsystem, CYLINDER, (x, -420, 45), (2.2, 2.2, 0.9), "card-base-%d" % idx, sink)
            spawn_sign(subsystem, card["action_id"], (x, -420, 130), "card-label-%d" % idx, sink, size=16)

    # Lighting: sun + sky light + sky sphere + light haze.
    sun = spawn_light(subsystem, unreal.DirectionalLight, (0, 0, 800), (-50, 30, 0), "sun", sink, intensity=7.0)
    spawn_light(subsystem, unreal.SkyLight, (0, 0, 500), (0, 0, 0), "skylight", sink, intensity=2.5)
    spawn_sky(subsystem, sun, sink)
    try:
        fog = subsystem.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 200))
        if fog:
            try:
                fog.set_editor_property("fog_density", 0.006)
            except Exception:  # noqa: BLE001
                pass
            fog.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("fog")])
    except Exception as exc:  # noqa: BLE001
        log("  fog skipped: %s" % exc, sink)

    # Player start for PIE.
    try:
        start = subsystem.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, -700, 120))
        if start:
            start.set_actor_rotation(unreal.Rotator(0, 90, 0), False)
            start.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("player-start")])
    except Exception as exc:  # noqa: BLE001
        log("  player start skipped: %s" % exc, sink)

    level_editor.save_current_level()

    total = len(subsystem.get_all_level_actors())
    log("  filled %s [%s/%s] (actors=%d)" % (asset_path, world_id, entry_id, total), sink)


def main():
    sink = []
    with MAP_INDEX.open(encoding="utf-8") as handle:
        entries = json.load(handle)["entries"]
    pages = load_pages()

    grass_mat = make_material(GROUND_MAT_PATH, GROUND_COLOR, 0.95, sink)
    blade_mat = make_material(BLADE_MAT_PATH, BLADE_COLOR, 0.85, sink)
    tuft_mesh = make_grass_tuft(sink)
    if not (grass_mat and blade_mat and tuft_mesh):
        log("FATAL: shared grass assets incomplete", sink)
        REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
        return 1

    # Middle world first, as requested.
    entries.sort(key=lambda e: 0 if e["world_id"] == "middle-world" else 1)

    for entry in entries:
        asset_path = entry["level_asset"]
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            log("SKIP missing map %s" % asset_path, sink)
            continue
        log("FILL %s -> %s" % (entry["world_id"], asset_path), sink)
        try:
            fill_level(asset_path, pages.get(world_key(entry)), grass_mat, blade_mat, tuft_mesh, sink)
        except Exception as exc:  # noqa: BLE001
            log("  ERROR %s" % exc, sink)

    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
