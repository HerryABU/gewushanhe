#!/usr/bin/env python3
"""Create the outer-world entry map asset (phase 1).

Run via UnrealEditor-Cmd with -run=pythonscript. Do not load the level in the
same process: a live reference to the freshly created world trips UE's
"World Memory Leaks" fatal check on shutdown. Phase 2 is configure-entry-map.py.
"""
import unreal

ASSET_DIR = "/Game/world/outer-world/sites/entry"
ASSET_PATH = ASSET_DIR + "/L-entry"


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(ASSET_PATH):
        unreal.log("entry map already exists: " + ASSET_PATH)
        return 0

    unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "L-entry", ASSET_DIR, unreal.World, unreal.WorldFactory()
    )
    if not unreal.EditorAssetLibrary.does_asset_exist(ASSET_PATH):
        unreal.log_error("failed to create entry map " + ASSET_PATH)
        return 1
    unreal.EditorAssetLibrary.save_asset(ASSET_PATH)
    unreal.log("created and saved entry map: " + ASSET_PATH)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
