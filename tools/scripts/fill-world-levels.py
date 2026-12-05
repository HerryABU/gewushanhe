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
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
PAGES = PROJECT / "Content" / "world" / "world-registry" / "entry-pages.json"
REPORT = PROJECT / "Saved" / "fill-world-levels.txt"

TAG = "GwsSceneFiller"
SKY_TAG = "GwsSky"
CUBE = "/Engine/BasicShapes/Cube"
CYLINDER = "/Engine/BasicShapes/Cylinder"
PLANE = "/Engine/BasicShapes/Plane"

TILE_MAT_PATH = "/Game/models/materials/M_GwsPavementTile"
SKY_CLASS_PATH = "/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C"

# Script-generated hanging scroll gate (inner/outer world portal).
SCROLL_FABRIC_MESH = "/Game/models/environment/SM_GwsScrollFabric"
SCROLL_ROLLER_MESH = "/Game/models/environment/SM_GwsScrollRoller"
SCROLL_PAPER_MAT = "/Game/models/materials/M_GwsScrollPaper"
SCROLL_WOOD_MAT = "/Game/models/materials/M_GwsScrollWood"
SCROLL_PAPER_COLOR = unreal.LinearColor(0.62, 0.52, 0.34, 1.0)
SCROLL_WOOD_COLOR = unreal.LinearColor(0.18, 0.09, 0.045, 1.0)

# Matte kerb paving: warm grey tile faces, dark grout lines.
TILE_FACE_COLOR = unreal.LinearColor(0.34, 0.34, 0.32, 1.0)
TILE_GROUT_COLOR = unreal.LinearColor(0.13, 0.13, 0.125, 1.0)
TILE_REPEAT = 36.0
TILE_GROUT_WIDTH = 0.035

# These four maps get dedicated scenes from fill-special-levels.py; the generic
# paving/gate filler must not overwrite them.
SPECIAL_ENTRY_POINTS = {"school", "sun-earth", "earth-moon", "solar-system"}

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


def make_tile_material(sink):
    """Procedural matte paving: UV grid -> grout mask -> lerp, no texture assets."""
    if unreal.EditorAssetLibrary.does_asset_exist(TILE_MAT_PATH):
        unreal.EditorAssetLibrary.delete_asset(TILE_MAT_PATH)
    unreal.EditorAssetLibrary.make_directory(TILE_MAT_PATH.rsplit("/", 1)[0])
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(
        TILE_MAT_PATH.rsplit("/", 1)[1], TILE_MAT_PATH.rsplit("/", 1)[0],
        unreal.Material, unreal.MaterialFactoryNew(),
    )
    if not mat:
        log("  FAILED to create material %s" % TILE_MAT_PATH, sink)
        return None

    lib = unreal.MaterialEditingLibrary

    def expr(cls, x, y):
        return lib.create_material_expression(mat, cls, x, y)

    def link(src, src_pin, dst, dst_pin):
        try:
            lib.connect_material_expressions(src, src_pin, dst, dst_pin)
        except Exception as exc:  # noqa: BLE001
            log("  tile link %s.%s -> %s.%s skipped: %s" % (
                src.get_name(), src_pin, dst.get_name(), dst_pin, exc), sink)

    uv = expr(unreal.MaterialExpressionTextureCoordinate, -960, -220)
    repeat = expr(unreal.MaterialExpressionConstant, -960, -80)
    repeat.set_editor_property("r", TILE_REPEAT)
    scaled = expr(unreal.MaterialExpressionMultiply, -760, -220)
    link(uv, "", scaled, "A")
    link(repeat, "", scaled, "B")

    frac = expr(unreal.MaterialExpressionFrac, -560, -220)
    link(scaled, "", frac, "")

    mask_x = expr(unreal.MaterialExpressionComponentMask, -360, -300)
    mask_x.set_editor_property("r", True)
    mask_x.set_editor_property("g", False)
    mask_x.set_editor_property("b", False)
    mask_x.set_editor_property("a", False)
    mask_y = expr(unreal.MaterialExpressionComponentMask, -360, -160)
    mask_y.set_editor_property("r", False)
    mask_y.set_editor_property("g", True)
    mask_y.set_editor_property("b", False)
    mask_y.set_editor_property("a", False)
    link(frac, "", mask_x, "")
    link(frac, "", mask_y, "")

    edge = expr(unreal.MaterialExpressionConstant, -360, -30)
    edge.set_editor_property("r", TILE_GROUT_WIDTH)
    step_x = expr(unreal.MaterialExpressionStep, -150, -300)
    step_y = expr(unreal.MaterialExpressionStep, -150, -160)
    link(edge, "", step_x, "X")
    link(mask_x, "", step_x, "Y")
    link(edge, "", step_y, "X")
    link(mask_y, "", step_y, "Y")

    face_mask = expr(unreal.MaterialExpressionMultiply, 50, -220)
    link(step_x, "", face_mask, "A")
    link(step_y, "", face_mask, "B")

    grout = expr(unreal.MaterialExpressionConstant3Vector, 250, -320)
    grout.set_editor_property("constant", TILE_GROUT_COLOR)
    face = expr(unreal.MaterialExpressionConstant3Vector, 250, -180)
    face.set_editor_property("constant", TILE_FACE_COLOR)
    blend = expr(unreal.MaterialExpressionLinearInterpolate, 450, -220)
    link(grout, "", blend, "A")
    link(face, "", blend, "B")
    link(face_mask, "", blend, "Alpha")

    try:
        lib.connect_material_property(blend, "", unreal.MaterialProperty.MP_BASE_COLOR)
    except Exception:  # noqa: BLE001
        lib.connect_material_property(face, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    rough = expr(unreal.MaterialExpressionConstant, 250, 120)
    rough.set_editor_property("r", 0.92)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(TILE_MAT_PATH)
    log("  generated matte tile material %s" % TILE_MAT_PATH, sink)
    return mat


def make_scroll_assets(sink):
    """Generate a hanging scroll fabric + two rollers via Geometry Scripting."""
    paper = make_material(SCROLL_PAPER_MAT, SCROLL_PAPER_COLOR, 0.78, sink)
    wood = make_material(SCROLL_WOOD_MAT, SCROLL_WOOD_COLOR, 0.65, sink)

    def box_asset(path, size_x, size_y, size_z):
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            return unreal.load_asset(path)
        dynamic_mesh = unreal.DynamicMesh()
        options = unreal.GeometryScriptPrimitiveOptions()
        transform = unreal.Transform(location=unreal.Vector(0.0, 0.0, 0.0))
        unreal.GeometryScript_Primitives.append_box(
            dynamic_mesh, options, transform,
            dimension_x=size_x, dimension_y=size_y, dimension_z=size_z,
            steps_x=0, steps_y=0, steps_z=0,
            origin=unreal.GeometryScriptPrimitiveOriginMode.BASE,
        )
        asset, outcome = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
            dynamic_mesh, path, unreal.GeometryScriptCreateNewStaticMeshAssetOptions(),
        )
        if not asset or outcome != unreal.GeometryScriptOutcomePins.SUCCESS:
            log("  FAILED scroll asset %s: %s" % (path, outcome), sink)
            return None
        unreal.EditorAssetLibrary.save_asset(path)
        log("  generated scroll asset %s" % path, sink)
        return asset

    fabric = box_asset(SCROLL_FABRIC_MESH, 360.0, 6.0, 280.0)
    roller = box_asset(SCROLL_ROLLER_MESH, 410.0, 18.0, 18.0)
    if not (paper and wood and fabric and roller):
        return None
    return fabric, roller, paper, wood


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


def fill_level(asset_path, page, tile_mat, scroll_assets, sink):
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_editor.load_level(asset_path)
    clear_filler(subsystem, sink)

    world_id = page["world_id"] if page else "unknown"
    entry_id = page["entry_point_id"] if page else "unknown"
    is_middle = world_id == "middle-world"

    # Ground: matte square paving; the dais and gate still mark the arrival point.
    spawn_mesh(subsystem, PLANE, (0, 0, 0), (60, 60, 1), "floor", sink, material=tile_mat)

    spawn_mesh(subsystem, CYLINDER, (0, 0, 30), (6, 6, 0.6), "dais", sink)
    spawn_mesh(subsystem, CUBE, (0, 0, 140), (1.2, 1.2, 2.4), "pillar", sink, rotation=(0, 0, 0))

    # Outer world uses the script-generated scroll gate; other worlds use a stone arch.
    if world_id == "outer-world" and scroll_assets:
        fabric, roller, paper, wood = scroll_assets
        spawn_mesh(subsystem, fabric.get_path_name(), (0, 260, 20), (1, 1, 1),
                   "scroll-fabric", sink, material=paper)
        spawn_mesh(subsystem, roller.get_path_name(), (0, 260, 20), (1, 1, 1),
                   "scroll-roller-bottom", sink, material=wood)
        spawn_mesh(subsystem, roller.get_path_name(), (0, 260, 300), (1, 1, 1),
                   "scroll-roller-top", sink, material=wood)
        spawn_sign(subsystem, "SCROLL GATE / INNER WORLD", (0, 120, 350), "scroll-sign", sink, size=28)
    else:
        for idx, x in enumerate((-360, 360)):
            spawn_mesh(subsystem, CUBE, (x, 260, 220), (1.0, 1.0, 4.4), "gate-post-%d" % idx, sink)
        spawn_mesh(subsystem, CUBE, (0, 260, 470), (7.4, 1.0, 0.8), "gate-lintel", sink)
        if world_id == "lower-world":
            gate_label = "LOWER WORLD GATE / SHANHE SCROLL LANDING"
        else:
            gate_label = "INNER WORLD GATE / %s" % world_id.upper()
        spawn_sign(subsystem, gate_label, (0, 300, 560), "gate-kind-sign", sink, size=20)
        if world_id == "middle-world" and entry_id == "gate-from-lower":
            spawn_sign(subsystem, "LOWER WORLD GATE -> shanhe-scroll", (520, 260, 300),
                       "lower-gate-sign", sink, size=18)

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

    tile_mat = make_tile_material(sink)
    if not tile_mat:
        log("FATAL: shared tile material incomplete", sink)
        REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
        return 1
    scroll_assets = make_scroll_assets(sink)
    if not scroll_assets:
        log("WARNING: scroll gate assets incomplete; outer world falls back to stone arch", sink)

    # Middle world first, as requested.
    entries.sort(key=lambda e: 0 if e["world_id"] == "middle-world" else 1)

    for entry in entries:
        if entry["entry_point_id"] in SPECIAL_ENTRY_POINTS:
            log("SKIP special map %s" % entry["level_asset"], sink)
            continue
        asset_path = entry["level_asset"]
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            log("SKIP missing map %s" % asset_path, sink)
            continue
        log("FILL %s -> %s" % (entry["world_id"], asset_path), sink)
        try:
            fill_level(asset_path, pages.get(world_key(entry)), tile_mat, scroll_assets, sink)
        except Exception as exc:  # noqa: BLE001
            log("  ERROR %s" % exc, sink)

    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
