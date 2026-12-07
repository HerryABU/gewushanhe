#!/usr/bin/env python3
"""Import public planet textures and build the shared textured materials.

SOURCE (downloaded assets — record URL so the repo stays text-only):
  earth_atmos_2048.jpg : https://threejs.org/examples/textures/planets/earth_atmos_2048.jpg
  moon_1024.jpg        : https://threejs.org/examples/textures/planets/moon_1024.jpg
    ^^ NASA public domain imagery, redistributed in the three.js examples.
  mercury.jpg          : https://www.solarsystemscope.com/textures/download/2k_mercury.jpg
  venus.jpg            : https://www.solarsystemscope.com/textures/download/2k_venus_surface.jpg
  mars.jpg             : https://www.solarsystemscope.com/textures/download/2k_mars.jpg
  jupiter.jpg          : https://www.solarsystemscope.com/textures/download/2k_jupiter.jpg
  saturn.jpg           : https://www.solarsystemscope.com/textures/download/2k_saturn.jpg
  uranus.jpg           : https://www.solarsystemscope.com/textures/download/2k_uranus.jpg
  neptune.jpg          : https://www.solarsystemscope.com/textures/download/2k_neptune.jpg
    ^^ Solar System Scope textures, CC BY 4.0 (https://www.solarsystemscope.com/textures/).

Files are stored locally under SourceAssets/Textures/Planets/ and imported into
UE by this script. Assets created here are stable paths consumed by
fill-special-levels.py. Per docs/asset-source-policy.md, the binary textures are
NOT committed; re-download from the URLs above to rebuild.
"""
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
REPORT = PROJECT / "Saved" / "import-planet-textures.txt"
SRC = PROJECT / "SourceAssets" / "Textures" / "Planets"
TEX_DIR = "/Game/models/textures"
MAT_DIR = "/Game/models/materials"

# (source file, destination texture asset, destination material asset)
JOBS = (
    ("earth_atmos_2048.jpg", "T-earth-albedo", "M-astro-earth-textured"),
    ("moon_1024.jpg", "T-moon-albedo", "M-astro-moon-textured"),
    ("mercury.jpg", "T-mercury-albedo", "M-astro-mercury-textured"),
    ("venus.jpg", "T-venus-albedo", "M-astro-venus-textured"),
    ("mars.jpg", "T-mars-albedo", "M-astro-mars-textured"),
    ("jupiter.jpg", "T-jupiter-albedo", "M-astro-jupiter-textured"),
    ("saturn.jpg", "T-saturn-albedo", "M-astro-saturn-textured"),
    ("uranus.jpg", "T-uranus-albedo", "M-astro-uranus-textured"),
    ("neptune.jpg", "T-neptune-albedo", "M-astro-neptune-textured"),
)


def log(line, sink):
    sink.append(str(line))
    unreal.log(str(line))


def import_texture(filename, asset_name, sink):
    path = TEX_DIR + "/" + asset_name
    source = SRC / filename
    if not source.is_file():
        log("  MISSING source %s" % source, sink)
        return None
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source))
    task.set_editor_property("destination_path", TEX_DIR)
    task.set_editor_property("destination_name", asset_name)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = unreal.load_asset(path)
    log("  imported %s -> %s" % (source.name, path), sink)
    return tex


def make_textured_material(name, texture, sink):
    path = MAT_DIR + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    unreal.EditorAssetLibrary.make_directory(MAT_DIR)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        log("  FAILED material %s" % path, sink)
        return None
    lib = unreal.MaterialEditingLibrary
    sample = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, -80)
    sample.set_editor_property("texture", texture)
    connected = False
    for pin in ("RGB", ""):
        try:
            lib.connect_material_property(sample, pin, unreal.MaterialProperty.MP_BASE_COLOR)
            connected = True
            break
        except Exception:  # noqa: BLE001
            continue
    if not connected:
        log("  base colour pin skipped for %s" % path, sink)
    rough = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -420, 160)
    rough.set_editor_property("r", 0.88)
    try:
        lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    except Exception:  # noqa: BLE001
        pass
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)
    log("  generated material %s" % path, sink)
    return mat


def main():
    sink = []
    unreal.EditorAssetLibrary.make_directory(TEX_DIR)
    for filename, tex_name, mat_name in JOBS:
        tex = import_texture(filename, tex_name, sink)
        if not tex:
            log("  FAILED texture %s" % tex_name, sink)
            continue
        make_textured_material(mat_name, tex, sink)
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
