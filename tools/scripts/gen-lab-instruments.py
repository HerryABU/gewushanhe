#!/usr/bin/env python3
"""Generate lab instrument StaticMeshes with UE Geometry Scripting (no Blender).

Covers physics (incline, field plates, wire, slider, resistor box) and chemistry
(test tube, beaker, delivery tube). All assets are idempotent: existing ones are
skipped, so re-running is safe.

Run with UnrealEditor-Cmd -run=pythonscript, separately from map creation.
Requires GeometryScripting + PythonScriptPlugin (already enabled in .uproject).
"""
import unreal

ASSET_DIR = "/Game/models/lab/instruments"
REPORT = "Saved/gen-lab-instruments.txt"


def log(sink, line):
    sink.append(str(line))
    unreal.log(str(line))


def make_asset(dynamic_mesh, path, sink):
    """Create (or skip) a StaticMesh from a DynamicMesh."""
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(sink, "skip existing: " + path)
        return True
    opts = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    asset, outcome = unreal.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        dynamic_mesh, path, opts)
    if not asset or outcome != unreal.GeometryScriptOutcomePins.SUCCESS:
        log(sink, "FAILED " + path + " outcome=" + str(outcome))
        return False
    unreal.EditorAssetLibrary.save_asset(path)
    log(sink, "generated " + path)
    return True


def box(name, dims, sink, origin=unreal.GeometryScriptPrimitiveOriginMode.BASE):
    mesh = unreal.DynamicMesh()
    opts = unreal.GeometryScriptPrimitiveOptions()
    unreal.GeometryScript_Primitives.append_box(
        mesh, opts, unreal.Transform(),
        dimension_x=dims[0], dimension_y=dims[1], dimension_z=dims[2],
        steps_x=0, steps_y=0, steps_z=0, origin=origin)
    return make_asset(mesh, ASSET_DIR + "/" + name, sink)


def cylinder(name, radius, height, sink, sides=32):
    mesh = unreal.DynamicMesh()
    opts = unreal.GeometryScriptPrimitiveOptions()
    unreal.GeometryScript_Primitives.append_cylinder(
        mesh, opts, unreal.Transform(),
        radius=radius, height=height,
        radial_steps=sides, height_steps=1,
        origin=unreal.GeometryScriptPrimitiveOriginMode.BASE)
    return make_asset(mesh, ASSET_DIR + "/" + name, sink)


def tube(name, outer_radius, inner_radius, height, sink, sides=32):
    """Hollow tube: outer cylinder minus inner cylinder (beaker / test tube)."""
    mesh = unreal.DynamicMesh()
    opts = unreal.GeometryScriptPrimitiveOptions()
    unreal.GeometryScript_Primitives.append_cylinder(
        mesh, opts, unreal.Transform(), radius=outer_radius, height=height,
        radial_steps=sides, height_steps=1,
        origin=unreal.GeometryScriptPrimitiveOriginMode.BASE)
    inner = unreal.DynamicMesh()
    unreal.GeometryScript_Primitives.append_cylinder(
        inner, opts, unreal.Transform(), radius=inner_radius, height=height + 4.0,
        radial_steps=sides, height_steps=1,
        origin=unreal.GeometryScriptPrimitiveOriginMode.BASE)
    result = unreal.GeometryScript_MeshBooleans.apply_mesh_boolean(
        mesh, unreal.Transform(), inner, unreal.Transform(),
        unreal.GeometryScriptBooleanOperation.SUBTRACT,
        unreal.GeometryScriptMeshBooleanOptions())
    if not result:
        unreal.log_warning("tube boolean subtract failed: " + name)
    return make_asset(result if result else mesh, ASSET_DIR + "/" + name, sink)


def wedge(name, run, rise, thickness, sink):
    """Inclined plane as a thin rotated box (Geometry Script has no primitive wedge)."""
    mesh = unreal.DynamicMesh()
    opts = unreal.GeometryScriptPrimitiveOptions()
    import math
    xf = unreal.Transform()
    # Transform.rotation needs a Quat, and this Python binding exposes Quat(x,y,z,w).
    # Rotation about +Y by atan2(rise, run) tilts +X upward into a ramp.
    angle = math.atan2(rise, run)
    xf.rotation = unreal.Quat(0.0, math.sin(angle / 2.0), 0.0, math.cos(angle / 2.0))
    unreal.GeometryScript_Primitives.append_box(
        mesh, opts, xf,
        dimension_x=(run * run + rise * rise) ** 0.5,
        dimension_y=thickness, dimension_z=8.0,
        steps_x=0, steps_y=0, steps_z=0,
        origin=unreal.GeometryScriptPrimitiveOriginMode.CENTER)
    return make_asset(mesh, ASSET_DIR + "/" + name, sink)


def named_panel(name, dims, sink):
    """Instrument faceplate / nameplate slab (material binding done in level)."""
    return box(name, dims, sink)


def terminal(name, radius, height, sink):
    """Binding post (red/black/green-yellow color assigned per spec in level)."""
    return cylinder(name, radius, height, sink, sides=16)


def main():
    sink = []
    unreal.EditorAssetLibrary.make_directory(ASSET_DIR)

    # ---- Physics apparatus (existing PoC) ----
    box("SM-lab-base-plate", (200.0, 200.0, 8.0), sink)
    wedge("SM-lab-incline", 300.0, 120.0, 160.0, sink)
    box("SM-lab-field-plate", (180.0, 180.0, 6.0), sink)   # capacitor plate
    cylinder("SM-lab-ball", 22.0, 22.0, sink)              # rolling ball (sphere-ish)
    cylinder("SM-lab-wire", 2.0, 300.0, sink, sides=12)   # connecting wire
    box("SM-lab-slider", (40.0, 30.0, 18.0), sink)        # rheostat slider
    box("SM-lab-resistor-box", (120.0, 80.0, 40.0), sink) # resistor box (existing PoC)

    # ---- Electrical instruments (7.A.5 list) ----
    # Oscilloscope: body + screen + knobs + three binding posts
    box("SM-inst-oscilloscope-body", (300.0, 180.0, 120.0), sink)
    box("SM-inst-oscilloscope-screen", (200.0, 140.0, 4.0), sink)
    cylinder("SM-inst-oscilloscope-knob", 14.0, 16.0, sink, sides=20)
    terminal("SM-inst-terminal-red", 7.0, 18.0, sink)      # positive
    terminal("SM-inst-terminal-black", 7.0, 18.0, sink)    # negative/common
    terminal("SM-inst-terminal-green", 7.0, 18.0, sink)    # earth (yellow-green)
    # Multimeter (digital)
    box("SM-inst-multimeter-body", (90.0, 160.0, 40.0), sink)
    named_panel("SM-inst-multimeter-display", (70.0, 32.0, 3.0), sink)
    cylinder("SM-inst-multimeter-dial", 24.0, 10.0, sink, sides=24)
    # DC power supply with internal resistance controls
    box("SM-inst-power-supply-body", (260.0, 160.0, 110.0), sink)
    named_panel("SM-inst-power-supply-panel", (220.0, 90.0, 3.0), sink)
    # Function generator
    box("SM-inst-signal-generator-body", (280.0, 140.0, 90.0), sink)
    cylinder("SM-inst-signal-generator-dial", 18.0, 12.0, sink, sides=20)
    # Ammeter / voltmeter (analog needle style)
    box("SM-inst-ammeter-body", (120.0, 90.0, 60.0), sink)
    named_panel("SM-inst-ammeter-face", (100.0, 70.0, 3.0), sink)
    box("SM-inst-voltmeter-body", (120.0, 90.0, 60.0), sink)
    named_panel("SM-inst-voltmeter-face", (100.0, 70.0, 3.0), sink)
    # Switch / fuse holder
    box("SM-inst-switch-box", (60.0, 40.0, 30.0), sink)
    cylinder("SM-inst-fuse-holder", 10.0, 40.0, sink)

    # ---- Optics apparatus ----
    box("SM-inst-optical-bench", (600.0, 60.0, 40.0), sink)  # 光具座
    cylinder("SM-inst-lens-convex", 60.0, 12.0, sink, sides=32)
    cylinder("SM-inst-lens-concave", 60.0, 8.0, sink, sides=32)
    wedge("SM-inst-prism", 90.0, 90.0, 60.0, sink)          # 棱镜
    box("SM-inst-double-slit", (40.0, 60.0, 3.0), sink)
    box("SM-inst-screen", (200.0, 160.0, 4.0), sink)
    cylinder("SM-inst-spectrometer-body", 70.0, 60.0, sink, sides=24)  # 分光计
    box("SM-inst-light-source", (80.0, 80.0, 120.0), sink)

    # ---- Mechanical / thermal apparatus ----
    cylinder("SM-inst-stopwatch", 45.0, 14.0, sink, sides=32)
    box("SM-inst-spring-scale", (30.0, 200.0, 20.0), sink)  # 弹簧测力计
    cylinder("SM-inst-balance-pan", 80.0, 12.0, sink, sides=32)
    cylinder("SM-inst-thermometer", 6.0, 200.0, sink, sides=12)
    cylinder("SM-inst-heater-plate", 120.0, 12.0, sink, sides=32)
    cylinder("SM-inst-alcohol-lamp", 40.0, 70.0, sink)

    # ---- Chemistry apparatus (existing + additions) ----
    tube("SM-lab-test-tube", 16.0, 12.0, 120.0, sink)
    tube("SM-lab-beaker", 70.0, 64.0, 90.0, sink)
    cylinder("SM-lab-delivery-tube", 4.0, 260.0, sink, sides=12)
    cylinder("SM-lab-flask", 55.0, 80.0, sink, sides=32)
    tube("SM-inst-burette", 10.0, 8.0, 400.0, sink)         # 滴定管
    tube("SM-inst-pipette", 8.0, 6.0, 200.0, sink)          # 移液管
    tube("SM-inst-graduated-cylinder", 30.0, 26.0, 200.0, sink)  # 量筒
    wedge("SM-inst-conical-flask", 60.0, 60.0, 90.0, sink)  # 锥形瓶 (approx)
    box("SM-inst-ph-meter", (90.0, 60.0, 35.0), sink)
    cylinder("SM-inst-crucible", 35.0, 45.0, sink)
    box("SM-inst-test-tube-rack", (180.0, 60.0, 50.0), sink)
    box("SM-inst-reagent-bottle", (55.0, 55.0, 120.0), sink)

    report = unreal.Paths.project_dir() + REPORT
    with open(report, "w", encoding="utf-8") as f:
        f.write("\n".join(sink))
    ok = sum(1 for line in sink if line.startswith(("generated ", "skip ")))
    bad = sum(1 for line in sink if line.startswith("FAILED"))
    unreal.log("gen-lab-instruments: ok=%d failed=%d report=%s" % (ok, bad, report))
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
