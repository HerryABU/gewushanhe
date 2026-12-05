#!/usr/bin/env python3
"""Fill every entry map with a minimal visible scene so the editor viewport is not black.

The levels created by create-entry-maps.py contain only a default Brush, so opening them
in the editor shows an empty black viewport. This script adds a floor, a platform, a
world-gate marker, a text sign and lighting, driven by entry-pages.json.

Run with UnrealEditor-Cmd -run=pythonscript, in a separate process from map creation.
Idempotent: removes previously spawned Gws filler actors before rebuilding.
"""
import json
import unreal
from pathlib import Path

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
PAGES = PROJECT / "Content" / "world" / "world-registry" / "entry-pages.json"
REPORT = PROJECT / "Saved" / "fill-world-levels.txt"

TAG = "GwsSceneFiller"
CUBE = "/Engine/BasicShapes/Cube"
CYLINDER = "/Engine/BasicShapes/Cylinder"
PLANE = "/Engine/BasicShapes/Plane"

# Fallback titles; real titles come from entry-pages.json via world_id + entry_point_id.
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


def spawn_mesh(subsystem, mesh_path, location, scale, tag, sink, rotation=None):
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


def fill_level(asset_path, page, sink):
    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_editor.load_level(asset_path)
    clear_filler(subsystem, sink)

    world_id = page["world_id"] if page else "unknown"
    is_middle = world_id == "middle-world"

    # Ground: a large flat plane so the viewport shows a horizon instead of void.
    spawn_mesh(subsystem, PLANE, (0, 0, 0), (60, 60, 1), "floor", sink)
    # Lower dais marking the arrival point.
    spawn_mesh(subsystem, CYLINDER, (0, 0, 30), (6, 6, 0.6), "dais", sink)
    spawn_mesh(subsystem, CUBE, (0, 0, 140), (1.2, 1.2, 2.4), "pillar", sink, rotation=(0, 0, 0))

    # World-gate arch: two posts and a lintel, tinted by placing around the dais.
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

    # Card markers arranged in a row; middle world gets a denser layout.
    if page:
        count = min(len(page.get("cards", [])), 8)
        spacing = 260 if is_middle else 320
        start_x = -(count - 1) * spacing / 2.0 if count else 0.0
        for idx, card in enumerate(page.get("cards", [])[:count]):
            x = start_x + idx * spacing
            spawn_mesh(subsystem, CYLINDER, (x, -420, 45), (2.2, 2.2, 0.9), "card-base-%d" % idx, sink)
            spawn_sign(subsystem, card["action_id"], (x, -420, 130), "card-label-%d" % idx, sink, size=16)

    # Lighting: sun + sky so the viewport is lit, not black.
    spawn_light(subsystem, unreal.DirectionalLight, (0, 0, 800), (-50, 30, 0), "sun", sink, intensity=6.0)
    spawn_light(subsystem, unreal.SkyLight, (0, 0, 500), (0, 0, 0), "skylight", sink, intensity=2.0)
    try:
        fog = subsystem.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 200))
        if fog:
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
    log("  filled %s (actors=%d)" % (asset_path, total), sink)


def main():
    sink = []
    with MAP_INDEX.open(encoding="utf-8") as handle:
        entries = json.load(handle)["entries"]
    pages = load_pages()

    # Middle world first, as requested.
    entries.sort(key=lambda e: 0 if e["world_id"] == "middle-world" else 1)

    for entry in entries:
        asset_path = entry["level_asset"]
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            log("SKIP missing map %s" % asset_path, sink)
            continue
        log("FILL %s -> %s" % (entry["world_id"], asset_path), sink)
        try:
            fill_level(asset_path, pages.get(world_key(entry)), sink)
        except Exception as exc:  # noqa: BLE001
            log("  ERROR %s" % exc, sink)

    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
