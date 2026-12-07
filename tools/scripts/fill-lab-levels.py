#!/usr/bin/env python3
"""Fill the physics/chemistry lab maps with generated apparatus and demo rigs.

Idempotent: actors tagged GwsLab are removed and respawned on each run.
Apparatus StaticMeshes come from gen-lab-instruments.py (run that first).

Run with UnrealEditor-Cmd -run=pythonscript, after gen-lab-instruments.py.
"""
import unreal
from pathlib import Path

PROJECT = Path(unreal.Paths.project_dir())
TAG = "GwsLab"
INST = "/Game/models/lab/instruments"
LEVELS = {
    "physics": "/Game/world/middle-world/workshop-city/lab/physics/L-physics",
    "chemistry": "/Game/world/middle-world/workshop-city/lab/chemistry/L-chemistry",
}
OUT = PROJECT / "Saved" / "fill-lab-levels.txt"

CUBE = "/Engine/BasicShapes/Cube"
SPHERE = "/Engine/BasicShapes/Sphere"
CYLINDER = "/Engine/BasicShapes/Cylinder"
MAT_BENCH = "/Game/models/materials/M-bench"
MAT_BENCH_FALLBACK = "/Game/models/materials/M-scroll-wood"


def log(sink, line):
    sink.append(str(line))
    unreal.log(str(line))


def load_mat(path):
    m = unreal.load_asset(path)
    return m if m else unreal.load_asset(MAT_BENCH_FALLBACK)


def spawn(sink, mesh_path, loc, scale, label, rot=None, mat=None):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(*(rot or (0, 0, 0))))
    actor.set_actor_label(label)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    mesh = actor.get_component_by_class(unreal.StaticMeshComponent)
    asset = unreal.load_asset(mesh_path)
    if asset:
        mesh.set_static_mesh(asset)
    if mat:
        mesh.set_material(0, mat)
    actor.tags = [TAG]
    log(sink, "spawn %-28s @ %s" % (label, loc))
    return actor


def sign(sink, text, loc, label, size=18):
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = sub.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(*loc), unreal.Rotator(0, 0, 0))
    actor.set_actor_label(label)
    comp = actor.get_component_by_class(unreal.TextRenderComponent)
    comp.set_text(unreal.Text(text))
    comp.set_world_size(size)
    actor.tags = [TAG]
    return actor


def clear_lab_actors():
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in list(sub.get_all_level_actors()):
        if TAG in [str(t) for t in actor.tags]:
            sub.destroy_actor(actor)


def fill_physics(sink):
    bench = load_mat(MAT_BENCH)
    # Incline + rolling ball (mechanics demo)
    spawn(sink, INST + "/SM-lab-incline", (0, 0, 40), (1, 1, 1), "gws-incline", (0, 0, 0), bench)
    spawn(sink, INST + "/SM-lab-ball", (140, 0, 130), (1, 1, 1), "gws-ball", mat=bench)
    sign(sink, "斜面小球 · a = g sin(theta)", (0, -260, 180), "gws-sign-incline", 20)

    # Parallel-plate capacitor: two plates + field arrows (electric field demo)
    spawn(sink, INST + "/SM-lab-field-plate", (420, 0, 60), (1, 1, 1), "gws-plate-pos", mat=bench)
    spawn(sink, INST + "/SM-lab-field-plate", (620, 0, 60), (1, 1, 1), "gws-plate-neg", mat=bench)
    for i in range(5):
        spawn(sink, INST + "/SM-lab-wire", (470 + i * 35, 0, 130), (0.02, 0.02, 0.5), "gws-field-line-%d" % i, mat=bench)
    sign(sink, "匀强电场 · E = U/d", (520, -260, 200), "gws-sign-field", 20)

    # Magnetic field lines: loop segments with a current-carrying wire
    spawn(sink, INST + "/SM-lab-wire", (900, 0, 120), (1, 1, 1), "gws-current-wire", (0, 90, 0), bench)
    for i in range(8):
        a = i * 45.0
        import math
        x = 900 + 90 * math.cos(math.radians(a))
        z = 120 + 90 * math.sin(math.radians(a))
        spawn(sink, INST + "/SM-lab-wire", (x, 0, z), (0.02, 0.02, 0.35), "gws-mag-line-%d" % i, (0, 0, a), bench)
    sign(sink, "磁场线 · F = qvB sin(theta)", (900, -260, 260), "gws-sign-magnetic", 20)

    # Circuit bench: resistor box + slider + wires
    spawn(sink, INST + "/SM-lab-resistor-box", (-420, 0, 30), (1, 1, 1), "gws-resistor-box", mat=bench)
    spawn(sink, INST + "/SM-lab-slider", (-220, 0, 30), (1, 1, 1), "gws-slider", mat=bench)
    sign(sink, "电路连接 · 电阻箱 / 滑动变阻器", (-320, -260, 160), "gws-sign-circuit", 20)
    sign(sink, "PHYSICS LAB · generated apparatus", (0, 520, 260), "gws-title", 26)


def fill_chemistry(sink):
    bench = load_mat(MAT_BENCH)
    # Test tube rack + beaker + flask + delivery tube
    spawn(sink, INST + "/SM-lab-test-tube", (0, 0, 40), (1, 1, 1), "gws-test-tube", mat=bench)
    spawn(sink, INST + "/SM-lab-test-tube", (120, 0, 40), (1, 1, 1), "gws-test-tube-2", mat=bench)
    spawn(sink, INST + "/SM-lab-beaker", (300, 0, 40), (1, 1, 1), "gws-beaker", mat=bench)
    spawn(sink, INST + "/SM-lab-flask", (520, 0, 40), (1, 1, 1), "gws-flask", mat=bench)
    spawn(sink, INST + "/SM-lab-delivery-tube", (520, 120, 160), (1, 1, 1), "gws-delivery-tube", (0, 90, 0), bench)
    sign(sink, "试管 + 烧杯 + 导管 · 气体制备", (260, -260, 180), "gws-sign-glassware", 20)
    sign(sink, "CHEMISTRY LAB · generated apparatus", (0, 520, 260), "gws-title", 26)


def main():
    sink = []
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    for key, level in LEVELS.items():
        log(sink, "=== %s ===" % level)
        editor.load_level(level)
        clear_lab_actors()
        if key == "physics":
            fill_physics(sink)
        else:
            fill_chemistry(sink)
        editor.save_current_level()

    OUT.write_text("\n".join(sink), encoding="utf-8")
    unreal.log("fill-lab-levels: spawned %d actors, report=%s" %
               (sum(1 for l in sink if l.startswith("spawn ")), OUT))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
