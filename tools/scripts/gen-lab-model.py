#!/usr/bin/env python3
"""PoC: generate a StaticMesh asset with UE Geometry Scripting (no Blender).

Run via UnrealEditor-Cmd with -run=pythonscript. Requires GeometryScripting and
PythonScriptPlugin enabled in the .uproject (already enabled for this project).
"""
import unreal

ASSET_DIR = "/Game/models/lab/instruments"
ASSET_PATH = ASSET_DIR + "/SM-resistor-box"


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(ASSET_PATH):
        unreal.log("model already exists: " + ASSET_PATH)
        return 0

    dynamic_mesh = unreal.DynamicMesh()
    primitive_options = unreal.GeometryScriptPrimitiveOptions()
    transform = unreal.Transform()
    origin = unreal.GeometryScriptPrimitiveOriginMode.BASE

    unreal.GeometryScript_Primitives.append_box(
        dynamic_mesh, primitive_options, transform,
        dimension_x=120.0, dimension_y=80.0, dimension_z=40.0,
        steps_x=0, steps_y=0, steps_z=0, origin=origin,
    )

    asset, outcome = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        dynamic_mesh,
        ASSET_PATH,
        unreal.GeometryScriptCreateNewStaticMeshAssetOptions(),
    )
    if not asset or outcome != unreal.GeometryScriptOutcomePins.SUCCESS:
        unreal.log_error("failed to create static mesh: " + ASSET_PATH + " outcome=" + str(outcome))
        return 1

    unreal.EditorAssetLibrary.save_asset(ASSET_PATH)
    unreal.log("generated static mesh: " + ASSET_PATH)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
