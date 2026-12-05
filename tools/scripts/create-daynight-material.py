#!/usr/bin/env python3
"""Build the HTML-style day/night earth material using official UE nodes.

Ports the reference page fragment shader (Saved/ref-earth.html):
    solarFacing     = dot(normalWS, sunDirection)
    daylightMask    = smoothstep(-0.06, 0.06, solarFacing)
    dayColor        = texture2D(dayMap, vUv).rgb
    liftedDayColor  = pow(max(dayColor, 0), 0.50)
    gentleDirectness= mix(1.0, 1.06, smoothstep(0.0, 0.9, max(solarFacing, 0)))
    daytime         = min(liftedDayColor * gentleDirectness * 1.12, 1)
    nighttime       = dayColor * 0.045
    color           = mix(nighttime, daytime, daylightMask)

The result is EMISSIVE, so scene lights cannot blow it out. Sun direction is
read from the Material Parameter Collection MPC-astro, which the game mode
writes every frame (and the editor preview script writes while previewing).
"""
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
REPORT = PROJECT / "Saved" / "create-daynight-material.txt"
MPC_DIR = "/Game/models/materials"
MPC_PATH = "/Game/models/materials/MPC-astro"
MAT_PATH = "/Game/models/materials/M-astro-earth-daynight"
TEX_PATH = "/Game/models/textures/T-earth-albedo"
SUN_PARAM = "SunDirection"


def log(line, sink):
    sink.append(str(line))
    unreal.log(str(line))


def ensure_mpc(sink):
    """MPC-astro.SunDirection exists as a real vector parameter."""
    lib = unreal.MaterialEditingLibrary
    del lib  # documented here for symmetry with build_material; no MPC helper
    if not unreal.EditorAssetLibrary.does_asset_exist(MPC_PATH):
        unreal.EditorAssetLibrary.make_directory(MPC_DIR)
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        mpc = tools.create_asset("MPC-astro", MPC_DIR, unreal.MaterialParameterCollection,
                                 unreal.MaterialParameterCollectionFactoryNew())
        if not mpc:
            log("  FAILED MPC", sink)
            return None
    else:
        mpc = unreal.load_asset(MPC_PATH)

    params = list(mpc.get_editor_property("vector_parameters") or [])
    found = next((p for p in params
                  if str(p.get_editor_property("parameter_name")) == SUN_PARAM), None)
    if found is None:
        # UE 5.8 exposes no keyword constructor for this UStruct: create it
        # empty, then set its two editor properties.
        found = unreal.CollectionVectorParameter()
        found.set_editor_property("parameter_name", unreal.Name(SUN_PARAM))
        found.set_editor_property("default_value", unreal.LinearColor(-1.0, 0.0, 0.0, 1.0))
        params.append(found)
        mpc.set_editor_property("vector_parameters", params)
        unreal.EditorAssetLibrary.save_asset(MPC_PATH)
        log("  added vector parameter %s = (-1,0,0)" % SUN_PARAM, sink)
    else:
        log("  reused vector parameter %s" % SUN_PARAM, sink)

    check = unreal.load_asset(MPC_PATH)
    saved = list(check.get_editor_property("vector_parameters") or [])
    for p in saved:
        log("  MPC param %s = %s" % (
            p.get_editor_property("parameter_name"), p.get_editor_property("default_value")), sink)
    return check


def connect(lib, src, src_pin, dst, dst_pin, sink):
    try:
        lib.connect_material_expressions(src, src_pin, dst, dst_pin)
    except Exception as exc:  # noqa: BLE001
        log("  CONNECT FAILED %s.%s -> %s.%s : %s" % (
            src.get_name(), src_pin, dst.get_name(), dst_pin, exc), sink)


def build_material(mpc, sink):
    lib = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(MAT_PATH):
        unreal.EditorAssetLibrary.delete_asset(MAT_PATH)
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset("M-astro-earth-daynight", "/Game/models/materials",
                             unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        log("  FAILED material", sink)
        return None

    def expr(cls, x, y):
        return lib.create_material_expression(mat, cls, x, y)

    def const(value, x, y):
        node = expr(unreal.MaterialExpressionConstant, x, y)
        node.set_editor_property("r", value)
        return node

    tex = expr(unreal.MaterialExpressionTextureSample, -1200, -320)
    texture = unreal.load_asset(TEX_PATH)
    if not texture:
        log("  MISSING texture %s" % TEX_PATH, sink)
    tex.set_editor_property("texture", texture)

    # solarFacing = dot(pixelNormalWS, MPC.SunDirection)
    normal = expr(unreal.MaterialExpressionPixelNormalWS, -1200, 260)
    sun = expr(unreal.MaterialExpressionCollectionParameter, -1200, 420)
    sun.set_editor_property("collection", mpc)
    sun.set_editor_property("parameter_name", unreal.Name(SUN_PARAM))
    dot = expr(unreal.MaterialExpressionDotProduct, -960, 280)
    connect(lib, normal, "", dot, "A", sink)
    connect(lib, sun, "", dot, "B", sink)

    # daylightMask = smoothstep(-0.06, 0.06, solarFacing)
    mask = expr(unreal.MaterialExpressionSmoothStep, -740, 280)
    mask.set_editor_property("const_min", -0.06)
    mask.set_editor_property("const_max", 0.06)
    connect(lib, dot, "", mask, "Value", sink)

    # daytime = min(pow(max(dayColor,0), 0.5) * gentleDirectness * 1.12, 1)
    zero = const(0.0, -1200, -480)
    clamped = expr(unreal.MaterialExpressionMax, -980, -320)
    connect(lib, tex, "RGB", clamped, "A", sink)
    connect(lib, zero, "", clamped, "B", sink)
    power = expr(unreal.MaterialExpressionPower, -760, -320)
    gamma = const(0.50, -980, -440)
    connect(lib, clamped, "", power, "Base", sink)
    connect(lib, gamma, "", power, "Exp", sink)

    facing_max = expr(unreal.MaterialExpressionMax, -740, 480)
    connect(lib, dot, "", facing_max, "A", sink)
    connect(lib, zero, "", facing_max, "B", sink)
    gentle = expr(unreal.MaterialExpressionSmoothStep, -540, 480)
    gentle.set_editor_property("const_min", 0.0)
    gentle.set_editor_property("const_max", 0.9)
    connect(lib, facing_max, "", gentle, "Value", sink)
    directness = expr(unreal.MaterialExpressionLinearInterpolate, -340, 480)
    connect(lib, const(1.0, -540, 600), "", directness, "A", sink)
    connect(lib, const(1.06, -540, 700), "", directness, "B", sink)
    connect(lib, gentle, "", directness, "Alpha", sink)

    exposed = expr(unreal.MaterialExpressionMultiply, -540, -320)
    connect(lib, power, "", exposed, "A", sink)
    connect(lib, directness, "", exposed, "B", sink)
    exposure = expr(unreal.MaterialExpressionMultiply, -340, -320)
    connect(lib, exposed, "", exposure, "A", sink)
    connect(lib, const(1.12, -540, -440), "", exposure, "B", sink)
    daytime = expr(unreal.MaterialExpressionMin, -140, -320)
    connect(lib, exposure, "", daytime, "A", sink)
    connect(lib, const(1.0, -340, -440), "", daytime, "B", sink)

    # nighttime = dayColor * 0.045
    night = expr(unreal.MaterialExpressionMultiply, -540, -100)
    connect(lib, tex, "RGB", night, "A", sink)
    connect(lib, const(0.045, -760, -100), "", night, "B", sink)

    # final = lerp(nighttime, daytime, daylightMask)
    final = expr(unreal.MaterialExpressionLinearInterpolate, 80, -120)
    connect(lib, night, "", final, "A", sink)
    connect(lib, daytime, "", final, "B", sink)
    connect(lib, mask, "", final, "Alpha", sink)
    try:
        lib.connect_material_property(final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    except Exception as exc:  # noqa: BLE001
        log("  EMISSIVE CONNECT FAILED: %s" % exc, sink)

    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MAT_PATH)

    emissive = lib.get_material_property_input_node(mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    log("  material %s expressions=%d emissive=%s" % (
        MAT_PATH, len(lib.get_material_expressions(mat)),
        emissive.get_name() if emissive else "NONE"), sink)
    return mat


def main():
    sink = []
    mpc = ensure_mpc(sink)
    if mpc:
        build_material(mpc, sink)
    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0 if mpc and "CONNECT FAILED" not in "\n".join(sink) else 1


if __name__ == "__main__":
    raise SystemExit(main())
