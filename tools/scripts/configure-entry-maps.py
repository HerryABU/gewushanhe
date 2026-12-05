#!/usr/bin/env python3
"""Assign the shared entry game mode to every map in world-map-entry.json.

Must run in a separate editor process from create-entry-maps.py.
"""
import json
import unreal
from pathlib import Path

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
GAME_MODE_CLASS = "/Script/gewushanhe.GwsEntryGameMode"
ASTRO_GAME_MODE_CLASS = "/Script/gewushanhe.GwsAstronomyGameMode"
ASTRO_ENTRY_POINTS = {"sun-earth", "earth-moon", "solar-system"}


def main():
    with MAP_INDEX.open(encoding="utf-8") as handle:
        data = json.load(handle)

    classes = {}
    for class_path in (GAME_MODE_CLASS, ASTRO_GAME_MODE_CLASS):
        game_mode = unreal.load_class(None, class_path)
        if not game_mode:
            unreal.log_error("failed to load game mode " + class_path)
            return 1
        classes[class_path] = game_mode

    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    configured = 0
    for entry in data["entries"]:
        asset_path = entry["level_asset"]
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            unreal.log_error("map missing: " + asset_path)
            return 1
        class_path = (ASTRO_GAME_MODE_CLASS if entry["entry_point_id"] in ASTRO_ENTRY_POINTS
                      else GAME_MODE_CLASS)
        level_editor.load_level(asset_path)
        world = unreal.EditorLevelLibrary.get_editor_world()
        world.get_world_settings().set_editor_property("default_game_mode", classes[class_path])
        level_editor.save_current_level()
        unreal.log("configured %s -> %s" % (asset_path, class_path))
        configured += 1

    unreal.log("entry maps configured: %d" % configured)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
