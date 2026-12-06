#!/usr/bin/env python3
"""Animate the sun-earth revolution stage inside the EDITOR viewport.

The editor does not run GameMode ticks, so the earth looks static there. Run
this script once from the editor Python console to drive the tagged rev-*
actors with a Slate tick callback. Everything is read from / written to the
live level actors; nothing is saved. Run it again to stop.

The preview also writes MPC-astro.SunDirection (the editor has no gameplay
MPC instance API), so the self-lit day/night terminator tracks the moving
earth. The MPC package is deliberately NOT saved; stopping restores its
spring-equinox default so an unrelated save cannot persist a random angle.

    py "C:/.../tools/scripts/preview-revolution-editor.py"

A module-level handle keeps the callback alive between invocations.
"""
import math
import time

import unreal

REV_SUN = (-4200.0, 0.0, 520.0)
REV_A = 1500.0
REV_B = 1380.0
EARTH_R = 190.0
TILT = math.radians(23.44)
SPEED = 0.16  # months per second
MPC_PATH = "/Game/models/materials/MPC-astro"
SUN_PARAM = "SunDirection"
SPRING_SUN = (-1.0, 0.0, 0.0)

STATE = {"handle": None, "running": False, "month": 3.0, "last": 0.0,
         "spun": False, "mpc": None, "mpc_last": 0.0}
TAG = "GwsSpecialFiller"


def tagged(prefix):
    out = []
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in sub.get_all_level_actors():
        try:
            tags = [str(t) for t in actor.get_editor_property("tags")]
        except Exception:  # noqa: BLE001
            tags = []
        if any(t.startswith(prefix) for t in tags):
            out.append(actor)
    return out


def point(month):
    phi = (month - 3.0) / 12.0 * 2.0 * math.pi
    return (REV_SUN[0] + REV_A * math.cos(phi),
            REV_SUN[1] - REV_B * math.sin(phi), REV_SUN[2])


def vec(p):
    return unreal.Vector(p[0], p[1], p[2])


def aim(actor, start, end, thickness=0.11):
    if not actor:
        return
    dx, dy, dz = end[0] - start[0], end[1] - start[1], end[2] - start[2]
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    if length < 1.0:
        return
    rot = unreal.MathLibrary.find_look_at_rotation(
        unreal.Vector(0, 0, 0), unreal.Vector(dx, dy, dz))
    actor.set_actor_location(vec(((start[0] + end[0]) / 2.0,
                                  (start[1] + end[1]) / 2.0,
                                  (start[2] + end[2]) / 2.0)), False)
    actor.set_actor_scale3d(unreal.Vector(length / 100.0, thickness, thickness))
    actor.set_actor_rotation(rot, False)


def write_sun_direction(direction):
    """Set the MPC default the material reads (no gameplay instance in editor)."""
    mpc = STATE["mpc"]
    if not mpc:
        mpc = unreal.load_asset(MPC_PATH)
        STATE["mpc"] = mpc
    if not mpc:
        return
    params = list(mpc.get_editor_property("vector_parameters") or [])
    for param in params:
        if str(param.get_editor_property("parameter_name")) != SUN_PARAM:
            continue
        param.set_editor_property("default_value", unreal.LinearColor(
            direction[0], direction[1], direction[2], 1.0))
        mpc.set_editor_property("vector_parameters", params)
        return


def tick(delta):
    if not STATE["running"]:
        return
    now = time.monotonic()
    dt = now - STATE["last"] if STATE["last"] else delta
    STATE["last"] = now
    STATE["month"] += dt * SPEED
    if STATE["month"] > 15.0:
        STATE["month"] -= 12.0

    earth = point(STATE["month"])
    by_tag = {}
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in sub.get_all_level_actors():
        try:
            tags = [str(t) for t in actor.get_editor_property("tags")]
        except Exception:  # noqa: BLE001
            continue
        for t in tags:
            if t.startswith("rev-"):
                by_tag[t] = actor

    globe = by_tag.get("rev-earth")
    if globe:
        globe.set_actor_location(vec(earth), False)
        if not STATE["spun"]:
            globe.set_actor_rotation(unreal.Rotator(-23.44, 0, 0), False)
            STATE["spun"] = True
        # Spin around the globe's LOCAL Z so the tilted axis stays fixed.
        globe.add_actor_local_rotation(unreal.Rotator(0, dt * 9.0, 0), False)
    tracer = by_tag.get("rev-orbit-tracer")
    if tracer:
        tracer.set_actor_location(vec(earth), False)

    # Subsolar point must use the SAME algorithm as the C++ GameMode:
    #   pole = (0, sin(tilt), cos(tilt));  decl = obliquity * sin(phi)
    #   projected = normalize(sunDir - pole*(sunDir·pole))
    #   subsolarDir = normalize(projected*cos(decl) + pole*sin(decl))
    # The old code computed `decl` in DEGREES then ignored it and aimed the
    # marker at the raw geometric sun direction -> wrong latitude. Fixed here.
    phi = (STATE["month"] - 3.0) / 12.0 * 2.0 * math.pi
    decl_rad = math.asin(math.sin(TILT) * math.sin(phi))  # radians, no deg round-trip
    to_sun = (REV_SUN[0] - earth[0], REV_SUN[1] - earth[1], REV_SUN[2] - earth[2])
    norm = math.sqrt(sum(c * c for c in to_sun))
    direction = tuple(c / norm for c in to_sun)
    pole = (0.0, math.sin(TILT), math.cos(TILT))
    dot = sum(direction[i] * pole[i] for i in range(3))
    proj = tuple(direction[i] - dot * pole[i] for i in range(3))
    pnorm = math.sqrt(sum(c * c for c in proj))
    proj = tuple(c / pnorm for c in proj)
    ss_dir = tuple(proj[i] * math.cos(decl_rad) + pole[i] * math.sin(decl_rad)
                   for i in range(3))
    ssnorm = math.sqrt(sum(c * c for c in ss_dir))
    ss_dir = tuple(c / ssnorm for c in ss_dir)
    # Keep the legacy collection in sync (harmless; the earth is now lit by
    # a real PointLight, so no self-lit terminator depends on this anymore).
    if now - STATE["mpc_last"] > 0.06:
        STATE["mpc_last"] = now
        write_sun_direction(direction)
    sub_pt = tuple(earth[i] + (EARTH_R + 4.0) * ss_dir[i] for i in range(3))
    marker = by_tag.get("rev-subsolar")
    if marker:
        marker.set_actor_location(vec(sub_pt), False)
    ray = by_tag.get("rev-direct-ray")
    if ray:
        aim(ray, REV_SUN, sub_pt)
    sign = by_tag.get("rev-subsolar-sign")
    if sign:
        sign.set_actor_location(vec((sub_pt[0] - 120, sub_pt[1] - 220, sub_pt[2] + 150)), False)


def main():
    if STATE["running"]:
        unreal.unregister_slate_post_tick_callback(STATE["handle"])
        STATE["running"] = False
        STATE["handle"] = None
        write_sun_direction(SPRING_SUN)
        for globe in tagged("rev-earth"):
            globe.set_actor_rotation(unreal.Rotator(-23.44, 0, 0), False)
        STATE["spun"] = False
        unreal.log("GwsAstro editor preview STOPPED")
        return
    if not tagged("rev-earth"):
        unreal.log_warning("GwsAstro: open L-sun-earth first")
        return
    STATE["last"] = 0.0
    STATE["handle"] = unreal.register_slate_post_tick_callback(tick)
    STATE["running"] = True
    unreal.log("GwsAstro editor preview RUNNING (run again to stop)")


if __name__ == "__main__":
    main()
