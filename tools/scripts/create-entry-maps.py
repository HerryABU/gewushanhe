#!/usr/bin/env python3
"""Create every entry-course map listed in world-map-entry.json.

Run with UnrealEditor-Cmd -run=pythonscript. Phase 1 only creates assets;
configure-entry-maps.py sets game modes in a separate process to avoid UE's
"World Memory Leaks" fatal check (create_asset + load_level in one process).
"""
import json
import unreal
from pathlib import Path

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"


def main():
    with MAP_INDEX.open(encoding="utf-8") as handle:
        data = json.load(handle)

    created = 0
    for entry in data["entries"]:
        asset_path = entry["level_asset"]
        if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            unreal.log("map exists: " + asset_path)
            continue
        name = asset_path.rsplit("/", 1)[1]
        folder = asset_path.rsplit("/", 1)[0]
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            name, folder, unreal.World, unreal.WorldFactory()
        )
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            unreal.log_error("failed to create map: " + asset_path)
            return 1
        unreal.EditorAssetLibrary.save_asset(asset_path)
        unreal.log("created map: " + asset_path)
        created += 1

    unreal.log("entry maps created: %d" % created)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
