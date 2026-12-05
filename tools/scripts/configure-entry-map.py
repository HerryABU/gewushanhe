#!/usr/bin/env python3
"""Configure the entry map's WorldSettings game mode (phase 2).

Must run in a separate editor process from create-entry-map.py.
"""
import unreal

ASSET_PATH = "/Game/world/outer-world/sites/entry/L-entry"
GAME_MODE_CLASS = "/Script/gewushanhe.GwsEntryGameMode"


def main():
    if not unreal.EditorAssetLibrary.does_asset_exist(ASSET_PATH):
        unreal.log_error("entry map missing: " + ASSET_PATH)
        return 1

    game_mode = unreal.load_class(None, GAME_MODE_CLASS)
    if not game_mode:
        unreal.log_error("failed to load game mode " + GAME_MODE_CLASS)
        return 1

    subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    subsystem.load_level(ASSET_PATH)
    world = unreal.EditorLevelLibrary.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", game_mode)
    subsystem.save_current_level()
    unreal.log("configured entry map: " + ASSET_PATH + " -> " + GAME_MODE_CLASS)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
