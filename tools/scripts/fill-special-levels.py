#!/usr/bin/env python3
"""Fill the school and astronomy maps with dedicated, shared-asset scenes.

Four maps are handled here instead of by fill-world-levels.py:
  outer-world / school       classroom + earth-standard lab + sun-earth model
  outer-world / sun-earth    shared earth, solar elevation, subsolar point, arc
  outer-world / earth-moon   shared earth + moon phases + sun direction
  outer-world / solar-system shared earth + eight planets on compressed orbits

The earth mesh is duplicated once from the engine sphere into the project and
referenced by all three astronomy maps, so there is exactly one earth asset.

Run with UnrealEditor-Cmd -run=pythonscript. Idempotent: only actors tagged
GwsSpecialFiller are removed on each rebuild.
"""
import json
import math
import re
from pathlib import Path

import unreal

PROJECT = Path(unreal.Paths.project_dir())
MAP_INDEX = PROJECT / "Content" / "world" / "world-registry" / "world-map-entry.json"
REPORT = PROJECT / "Saved" / "fill-special-levels.txt"

TAG = "GwsSpecialFiller"
SPHERE_SRC = "/Engine/BasicShapes/Sphere"
EARTH_MESH = "/Game/models/environment/SM-earth"
CUBE = "/Engine/BasicShapes/Cube"
CYLINDER = "/Engine/BasicShapes/Cylinder"
PLANE = "/Engine/BasicShapes/Plane"
TILE_MAT = "/Game/models/materials/M-pavement-tile"
SKY_CLASS = "/Engine/EngineSky/BP_Sky_Sphere.BP_Sky_Sphere_C"

MAT_PREFIX = "/Game/models/materials/M-astro-"
EARTH_TEXTURED_MAT = "/Game/models/materials/M-astro-earth-textured"
MOON_TEXTURED_MAT = "/Game/models/materials/M-astro-moon-textured"
COLORS = {
    "Ocean": (0.06, 0.28, 0.62, 1.0),
    "Land": (0.16, 0.44, 0.18, 1.0),
    "Sun": (1.0, 0.72, 0.16, 1.0),
    "Moon": (0.68, 0.68, 0.66, 1.0),
    "Subsolar": (0.92, 0.12, 0.10, 1.0),
    "Chalkboard": (0.05, 0.18, 0.10, 1.0),
    "Desk": (0.48, 0.32, 0.18, 1.0),
    "Bench": (0.34, 0.38, 0.42, 1.0),
    "Ecliptic": (0.85, 0.70, 0.22, 1.0),   # gold: Earth's orbital plane
    "Equator": (0.20, 0.72, 0.86, 1.0),    # cyan: Earth's equatorial plane
    "GraticuleEquator": (0.95, 0.94, 0.30, 1.0),  # yellow: surface equator
    "GraticuleTropic": (0.98, 0.46, 0.14, 1.0),   # orange: tropics +/-23.44
    "GraticulePolar": (0.46, 0.86, 1.00, 1.0),    # ice blue: polar circles
    "Meridian": (0.32, 0.78, 0.54, 1.0),          # green: meridians at 15 deg
}
PLANETS = [
    ("Mercury", 0.39, 0.38, (0.46, 0.44, 0.40, 1.0)),
    ("Venus", 0.72, 0.95, (0.86, 0.72, 0.34, 1.0)),
    ("Earth", 1.00, 1.00, (0.10, 0.38, 0.78, 1.0)),
    ("Mars", 1.52, 0.53, (0.78, 0.30, 0.18, 1.0)),
    ("Jupiter", 5.20, 11.20, (0.78, 0.62, 0.44, 1.0)),
    ("Saturn", 9.54, 9.45, (0.86, 0.79, 0.52, 1.0)),
    ("Uranus", 19.20, 4.00, (0.42, 0.82, 0.86, 1.0)),
    ("Neptune", 30.10, 3.90, (0.18, 0.34, 0.76, 1.0)),
]

# Fixed demonstration epoch (summer solstice) so readouts are reproducible.
AXIAL_TILT = 23.44
DEMO_JULIAN_DAY = 2461230.5
DEMO_DECLINATION = AXIAL_TILT
DEMO_LATITUDE = 39.9
DEMO_ELEVATION = 90.0 - (DEMO_LATITUDE - DEMO_DECLINATION)


def log(line, sink):
    sink.append(str(line))
    unreal.log(str(line))


def kebab(name):
    """CamelCase -> lowercase kebab-case for requirement 19.3 asset slugs."""
    return re.sub(r"(?<!^)(?=[A-Z])", "-", name).lower()


def clear_filler(subsystem, sink):
    removed = 0
    for actor in list(subsystem.get_all_level_actors()):
        try:
            tags = [str(tag) for tag in actor.get_editor_property("tags")]
        except Exception:  # noqa: BLE001
            tags = []
        if TAG in tags:
            subsystem.destroy_actor(actor)
            removed += 1
    if removed:
        log("  removed %d old special actors" % removed, sink)
    return removed


def make_material(path, color, sink, emissive=False):
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    unreal.EditorAssetLibrary.make_directory(path.rsplit("/", 1)[0])
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(
        path.rsplit("/", 1)[1], path.rsplit("/", 1)[0],
        unreal.Material, unreal.MaterialFactoryNew(),
    )
    if not mat:
        log("  FAILED material %s" % path, sink)
        return None
    lib = unreal.MaterialEditingLibrary
    colour = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -420, -80)
    colour.set_editor_property("constant", unreal.LinearColor(*color))
    connected = False
    for pin in ("", "RGB"):
        try:
            lib.connect_material_property(colour, pin, unreal.MaterialProperty.MP_BASE_COLOR)
            connected = True
            break
        except Exception:  # noqa: BLE001
            continue
    if not connected:
        log("  base colour pin skipped for %s" % path, sink)
    if emissive:
        try:
            lib.connect_material_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        except Exception as exc:  # noqa: BLE001
            log("  emissive skipped for %s: %s" % (path, exc), sink)
    rough = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -420, 140)
    rough.set_editor_property("r", 0.82)
    try:
        lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    except Exception:  # noqa: BLE001
        pass
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)
    return mat


def make_shared_assets(sink):
    """One earth mesh asset for all astronomy maps plus a small material set."""
    if unreal.EditorAssetLibrary.does_asset_exist(EARTH_MESH):
        earth = unreal.load_asset(EARTH_MESH)
    else:
        unreal.EditorAssetLibrary.make_directory(EARTH_MESH.rsplit("/", 1)[0])
        earth = unreal.EditorAssetLibrary.duplicate_asset(SPHERE_SRC, EARTH_MESH)
        if earth:
            unreal.EditorAssetLibrary.save_asset(EARTH_MESH)
            log("  duplicated shared earth mesh %s" % EARTH_MESH, sink)
        else:
            log("  FAILED to duplicate earth mesh; using engine sphere", sink)
            earth = unreal.load_asset(SPHERE_SRC)

    mats = {name: make_material(MAT_PREFIX + kebab(name), color, sink, emissive=(name == "Sun"))
            for name, color in COLORS.items()}
    for _name, _au, _radius, color in PLANETS:
        key = "Planet" + _name
        mats[key] = make_material(MAT_PREFIX + kebab(key), color, sink)
    for label, path in (("EarthTextured", EARTH_TEXTURED_MAT), ("MoonTextured", MOON_TEXTURED_MAT)):
        mats[label] = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
        if not mats[label]:
            log("  MISSING textured material %s" % path, sink)
    earth_path = earth.get_path_name() if earth else SPHERE_SRC
    return earth_path, mats


def pick(mats, key, fallback):
    """Use the textured material when present, otherwise the solid-colour one."""
    return mats.get(key) or mats.get(fallback)


def spawn(subsystem, mesh_path, location, scale, tag, sink, rotation=None, material=None):
    mesh = unreal.load_asset(mesh_path)
    if not mesh:
        log("  MISSING mesh %s" % mesh_path, sink)
        return None
    actor = subsystem.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*location))
    if not actor:
        return None
    comp = actor.get_editor_property("static_mesh_component")
    comp.set_static_mesh(mesh)
    if material:
        comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    if rotation is not None:
        actor.set_actor_rotation(unreal.Rotator(*rotation), False)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def sign(subsystem, text, location, tag, sink, size=22.0):
    actor = subsystem.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(*location))
    if not actor:
        return None
    try:
        comp = actor.get_editor_property("text_render")
        comp.set_text(unreal.Text(str(text)))
        comp.set_editor_property("world_size", size)
        comp.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    except Exception as exc:  # noqa: BLE001
        log("  sign text skipped: %s" % exc, sink)
    actor.set_actor_rotation(unreal.Rotator(0, 0, 90), False)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def light(subsystem, light_class, location, rotation, tag, sink, intensity=None):
    actor = subsystem.spawn_actor_from_class(light_class, unreal.Vector(*location))
    if not actor:
        return None
    actor.set_actor_rotation(unreal.Rotator(*rotation), False)
    if intensity is not None:
        try:
            key = "directional_light_component" if light_class is unreal.DirectionalLight else "light_component"
            actor.get_editor_property(key).set_editor_property("intensity", intensity)
        except Exception as exc:  # noqa: BLE001
            log("  intensity skipped: %s" % exc, sink)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def beam(subsystem, start, end, thickness, tag, sink, material=None):
    """Thin cube oriented along start->end, used for light rays and ground lines."""
    dx, dy, dz = [end[i] - start[i] for i in range(3)]
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    if length < 1.0:
        return None
    direction = unreal.Vector(dx, dy, dz)
    rot = unreal.MathLibrary.find_look_at_rotation(unreal.Vector(0, 0, 0), direction)
    mid = ((start[0] + end[0]) / 2.0, (start[1] + end[1]) / 2.0, (start[2] + end[2]) / 2.0)
    actor = subsystem.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*mid))
    if not actor:
        return None
    comp = actor.get_editor_property("static_mesh_component")
    comp.set_static_mesh(unreal.load_asset(CUBE))
    if material:
        comp.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(length / 100.0, thickness, thickness))
    actor.set_actor_rotation(rot, False)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def reference_planes(subsystem, center, radius, mats, sink, with_axis=True):
    """Gold horizontal ecliptic ring + cyan equatorial ring tilted AXIAL_TILT.

    The tilt is applied about X with the same sign as the earth actor's roll,
    so the visible angle between the two rings equals the obliquity. An axis
    beam through the earth centre is the normal of the equatorial plane.
    """
    segments = 48
    tilt = math.radians(AXIAL_TILT)

    def ring_point(t, tilted):
        x = radius * math.cos(t)
        y = radius * math.sin(t)
        if tilted:
            y2 = y * math.cos(tilt)
            z2 = -y * math.sin(tilt)
        else:
            y2, z2 = y, 0.0
        return (center[0] + x, center[1] + y2, center[2] + z2)

    for tilted, key, tag in ((False, "Ecliptic", "ecliptic"), (True, "Equator", "equator")):
        material = mats.get(key)
        for idx in range(segments):
            a = 2.0 * math.pi * idx / segments
            b = 2.0 * math.pi * (idx + 1) / segments
            beam(subsystem, ring_point(a, tilted), ring_point(b, tilted), 0.026,
                 "%s-%02d" % (tag, idx), sink, material)

    if with_axis:
        half = radius * 0.80
        axis = (0.0, math.sin(tilt), math.cos(tilt))
        start = tuple(center[i] - half * axis[i] for i in range(3))
        end = tuple(center[i] + half * axis[i] for i in range(3))
        beam(subsystem, start, end, 0.05, "earth-axis", sink, mats.get("Moon"))
    sign(subsystem, "ECLIPTIC(GOLD) vs EQUATOR(CYAN) OBLIQUITY=%.2f DEG" % AXIAL_TILT,
         (center[0], center[1] - radius - 160, center[2] + 90), "obliquity", sink, 16)


def earth_graticule(subsystem, center, radius, mats, sink):
    """Surface equator, tropics, polar circles and 15-degree interval meridians.

    Points are computed in the earth's local frame then rolled about X with
    the same sign as the earth actor (roll = -AXIAL_TILT), so every line stays
    glued to the textured sphere from any orbit angle.
    """
    tilt = math.radians(AXIAL_TILT)
    surface = radius + 2.0

    def surface_point(lat_deg, lon_deg):
        lat = math.radians(lat_deg)
        lon = math.radians(lon_deg)
        x = surface * math.cos(lat) * math.cos(lon)
        y = surface * math.cos(lat) * math.sin(lon)
        z = surface * math.sin(lat)
        # Roll by -AXIAL_TILT, identical to reference_planes' tilted ring.
        y2 = y * math.cos(tilt) + z * math.sin(tilt)
        z2 = -y * math.sin(tilt) + z * math.cos(tilt)
        return (center[0] + x, center[1] + y2, center[2] + z2)

    parallels = (
        ("equator", 0.0, "GraticuleEquator"),
        ("tropic-north", AXIAL_TILT, "GraticuleTropic"),
        ("tropic-south", -AXIAL_TILT, "GraticuleTropic"),
        ("polar-north", 90.0 - AXIAL_TILT, "GraticulePolar"),
        ("polar-south", -(90.0 - AXIAL_TILT), "GraticulePolar"),
    )
    parallel_segments = 30
    for tag_name, lat_deg, mat_key in parallels:
        for idx in range(parallel_segments):
            a = 360.0 * idx / parallel_segments
            b = 360.0 * (idx + 1) / parallel_segments
            beam(subsystem, surface_point(lat_deg, a), surface_point(lat_deg, b),
                 0.020, "graticule-%s-%02d" % (tag_name, idx), sink, mats.get(mat_key))

    meridian_segments = 16
    for lon_deg in range(0, 360, 45):
        for idx in range(meridian_segments):
            a = -90.0 + 180.0 * idx / meridian_segments
            b = -90.0 + 180.0 * (idx + 1) / meridian_segments
            beam(subsystem, surface_point(a, lon_deg), surface_point(b, lon_deg),
                 0.014, "meridian-%03d-%02d" % (lon_deg, idx), sink, mats.get("Meridian"))

    sign(subsystem, "EARTH GRATICULE: EQUATOR / TROPICS +/-23.44 / POLAR +/-66.56 / MERIDIANS 45DEG",
         (center[0], center[1] + radius + 210, center[2] + 110), "graticule-title", sink, 14)


def solar_diurnal_panel(subsystem, origin, radius, mats, sink):
    """Observation deck: horizon compass + rise/noon/set for three declinations.

    Latitude -> noon altitude h = 90 - |lat - decl|.
    Sunrise/sunset azimuth from the east: sin(amplitude) = sin(decl) / cos(lat).
    Azimuth measured clockwise from north: rise = 90 - amplitude, set = 270 + amplitude.
    This makes the subsolar-point / altitude / rise-set relation explicit.
    """
    lat = math.radians(DEMO_LATITUDE)
    seasons = (
        ("SUMMER", AXIAL_TILT, "Subsolar"),   # decl +23.44 -> NE rise, NW set
        ("EQUINOX", 0.0, "Ecliptic"),         # decl 0 -> due E/W
        ("WINTER", -AXIAL_TILT, "Equator"),   # decl -23.44 -> SE rise, SW set
    )

    # Horizon ring (32 segments) on the deck plane.
    segments = 32
    for idx in range(segments):
        a = 2.0 * math.pi * idx / segments
        b = 2.0 * math.pi * (idx + 1) / segments
        pa = (origin[0] + radius * math.cos(a), origin[1] + radius * math.sin(a), origin[2])
        pb = (origin[0] + radius * math.cos(b), origin[1] + radius * math.sin(b), origin[2])
        beam(subsystem, pa, pb, 0.022, "horizon-ring-%02d" % idx, sink, mats.get("Moon"))

    # Cardinal markers: +Y north, +X east (matches compass azimuth convention).
    for label, dx, dy, tag in (("N", 0.0, 1.0, "north"), ("S", 0.0, -1.0, "south"),
                               ("E", 1.0, 0.0, "east"), ("W", -1.0, 0.0, "west")):
        px = origin[0] + dx * (radius + 90)
        py = origin[1] + dy * (radius + 90)
        spawn(subsystem, SPHERE_SRC, (px, py, origin[2]), (0.7, 0.7, 0.7),
              "compass-" + tag, sink, material=mats.get("Moon"))
        sign(subsystem, label, (px, py, origin[2] + 90), "compass-label-" + tag, sink, 20)

    for name, decl_deg, mat_key in seasons:
        decl = math.radians(decl_deg)
        alt = 90.0 - abs(DEMO_LATITUDE - decl_deg)
        amp = math.degrees(math.asin(max(-1.0, min(1.0, math.sin(decl) / math.cos(lat)))))
        rise_az = 90.0 - amp
        set_az = 270.0 + amp
        material = mats.get(mat_key)

        def azimuth_point(az_deg):
            a = math.radians(az_deg)
            return (origin[0] + radius * math.sin(a), origin[1] + radius * math.cos(a), origin[2])

        rise_pt = azimuth_point(rise_az)
        set_pt = azimuth_point(set_az)
        beam(subsystem, origin, rise_pt, 0.045, "rise-ray-" + name.lower(), sink, material)
        beam(subsystem, origin, set_pt, 0.045, "set-ray-" + name.lower(), sink, material)
        # Noon sun in the southern sky at altitude h: horizontal towards -Y.
        h = math.radians(alt)
        noon_pt = (origin[0], origin[1] - radius * math.cos(h), origin[2] + radius * math.sin(h))
        beam(subsystem, origin, noon_pt, 0.06, "noon-ray-" + name.lower(), sink, material)
        spawn(subsystem, SPHERE_SRC, noon_pt, (1.0, 1.0, 1.0), "noon-sun-" + name.lower(),
              sink, material=material)
        rise_name = "NE" if decl_deg > 0 else ("SE" if decl_deg < 0 else "E")
        set_name = "NW" if decl_deg > 0 else ("SW" if decl_deg < 0 else "W")
        sign(subsystem, "%s DECL=%+.2f NOON=%.2f RISE %s %.1f SET %s %.1f" % (
            name, decl_deg, alt, rise_name, rise_az, set_name, set_az),
            (origin[0], origin[1] - radius - 190, origin[2] + 150 + 70 * seasons.index((name, decl_deg, mat_key))),
            "season-" + name.lower(), sink, 14)

    sign(subsystem, "SUN ALTITUDE / RISE-SET AZIMUTH vs SUBSOLAR POINT (LAT %.1fN)" % DEMO_LATITUDE,
         (origin[0], origin[1] + radius + 180, origin[2] + 130), "diurnal-title", sink, 17)


def sky(subsystem, sun, sink):
    sky_class = unreal.load_object(None, SKY_CLASS)
    if not sky_class:
        return None
    actor = subsystem.spawn_actor_from_class(sky_class, unreal.Vector(0, 0, 0))
    if not actor:
        return None
    actor.set_actor_scale3d(unreal.Vector(100, 100, 100))
    if sun:
        try:
            actor.set_editor_property("Directional Light Actor", sun)
        except Exception:  # noqa: BLE001
            pass
    for method in ("refresh_material", "update_sun_direction"):
        try:
            getattr(actor, method)()
        except Exception:  # noqa: BLE001
            pass
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("sky")])
    return actor


def player_start(subsystem, sink):
    try:
        actor = subsystem.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, -900, 160))
        actor.set_actor_rotation(unreal.Rotator(0, 90, 0), False)
        actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("player-start")])
    except Exception as exc:  # noqa: BLE001
        log("  player start skipped: %s" % exc, sink)


def fill_school(subsystem, earth_path, mats, sink):
    tile = unreal.load_asset(TILE_MAT)
    spawn(subsystem, PLANE, (0, 0, 0), (36, 36, 1), "floor", sink, material=tile)
    sign(subsystem, "OUTER WORLD / SCHOOL - CLASSROOM + EARTH LAB", (0, -520, 330), "title", sink, 30)

    # Classroom: chalkboard, podium and a 3x4 grid of desks.
    spawn(subsystem, CUBE, (-620, 120, 240), (9.0, 0.4, 4.0), "chalkboard", sink,
          material=mats["Chalkboard"])
    spawn(subsystem, CUBE, (-620, -60, 110), (3.0, 2.0, 2.2), "podium", sink, material=mats["Desk"])
    for row in range(3):
        for col in range(4):
            x = -260 + col * 200
            y = -40 + row * 240
            spawn(subsystem, CUBE, (x, y, 76), (1.5, 0.9, 0.12), "desk-top-%d-%d" % (row, col),
                  sink, material=mats["Desk"])
            spawn(subsystem, CUBE, (x, y, 38), (0.12, 0.12, 0.76), "desk-leg-%d-%d" % (row, col),
                  sink, material=mats["Bench"])
    sign(subsystem, "CLASSROOM - 3x4 DESKS / CHALKBOARD", (-620, 420, 470), "classroom", sink, 18)

    # Earth-standard physics lab: bench, apparatus and reproducible constants.
    spawn(subsystem, CUBE, (560, 220, 92), (6.0, 2.2, 0.18), "lab-bench", sink,
          material=mats["Bench"])
    for idx in range(3):
        spawn(subsystem, CYLINDER, (300 + idx * 260, 220, 130), (0.6, 0.6, 0.7),
              "apparatus-%d" % idx, sink, material=mats["PlanetMercury"])
    sign(subsystem, "EARTH LAB g=9.80665 DT=1/240 STANDARD", (560, 520, 330), "earth-lab", sink, 20)

    # A small sun-earth model that previews the astronomy demo next door.
    spawn(subsystem, earth_path, (900, -320, 200), (0.55, 0.55, 0.55), "model-earth", sink,
          rotation=(-AXIAL_TILT, 0, 0), material=pick(mats, "EarthTextured", "Ocean"))
    spawn(subsystem, SPHERE_SRC, (1180, -320, 260), (1.1, 1.1, 1.1), "model-sun", sink,
          material=mats["Sun"])
    beam(subsystem, (1180, -320, 260), (900, -320, 200), 0.06, "model-ray", sink, mats["Sun"])
    sign(subsystem, "SUN-EARTH MODEL -> astro.sun-earth", (1040, -560, 420), "model-sign", sink, 18)

    sun = light(subsystem, unreal.DirectionalLight, (0, 0, 900), (-52, 28, 0), "sun", sink, intensity=7.0)
    light(subsystem, unreal.SkyLight, (0, 0, 600), (0, 0, 0), "skylight", sink, intensity=2.4)
    sky(subsystem, sun, sink)
    player_start(subsystem, sink)


def fill_sun_earth(subsystem, earth_path, mats, sink):
    earth_center = (0.0, 0.0, 420.0)
    earth_radius = 190.0
    sun_pos = (1250.0, 0.0, 780.0)

    # The shared earth asset uses the real albedo texture; axial tilt is baked
    # into the actor rotation so the subsolar point stays reproducible.
    earth_mat = pick(mats, "EarthTextured", "Ocean")
    spawn(subsystem, earth_path, earth_center, (3.8, 3.8, 3.8), "earth", sink,
          rotation=(-AXIAL_TILT, 0, 0), material=earth_mat)
    reference_planes(subsystem, earth_center, 300.0, mats, sink)
    earth_graticule(subsystem, earth_center, earth_radius, mats, sink)

    spawn(subsystem, SPHERE_SRC, sun_pos, (7.0, 7.0, 7.0), "sun", sink, material=mats["Sun"])
    light(subsystem, unreal.DirectionalLight, sun_pos, (-32, 180, 0), "sun-light", sink, intensity=9.0)
    light(subsystem, unreal.SkyLight, (0, 0, 600), (0, 0, 0), "skylight", sink, intensity=1.2)

    # Subsolar point: surface point on the earth-facing side of the sun.
    dx, dy, dz = [sun_pos[i] - earth_center[i] for i in range(3)]
    norm = math.sqrt(dx * dx + dy * dy + dz * dz)
    subsolar = tuple(earth_center[i] + earth_radius * (sun_pos[i] - earth_center[i]) / norm
                     for i in range(3))
    spawn(subsystem, earth_path, subsolar, (0.42, 0.42, 0.42), "subsolar-point", sink,
          material=mats["Subsolar"])
    beam(subsystem, sun_pos, subsolar, 0.10, "solar-ray", sink, mats["Sun"])
    sign(subsystem, "SUBSOLAR POINT DECL=+23.44", (subsolar[0], subsolar[1] - 260, subsolar[2] + 120),
         "subsolar-sign", sink, 17)

    # Observer at 39.9N: local horizon plus elevation ray toward the sun.
    observer = (0.0, -earth_radius - 30.0, earth_center[2] + 40.0)
    spawn(subsystem, earth_path, observer, (0.34, 0.34, 0.34), "observer", sink,
          material=mats["Subsolar"])
    horizon_end = (observer[0] + 430.0, observer[1], observer[2])
    beam(subsystem, observer, horizon_end, 0.05, "horizon", sink, mats["Moon"])
    ray_end = (observer[0] + 430.0 * math.cos(math.radians(DEMO_ELEVATION)),
               observer[1], observer[2] + 430.0 * math.sin(math.radians(DEMO_ELEVATION)))
    beam(subsystem, observer, ray_end, 0.07, "elevation-ray", sink, mats["Sun"])
    sign(subsystem, "SOLAR ELEVATION=%.2f DEG LAT=%.1f" % (DEMO_ELEVATION, DEMO_LATITUDE),
         (observer[0] + 240, observer[1] - 140, observer[2] + 260), "elevation-sign", sink, 18)

    # Five-step sun arc: rise -> noon -> set, visible from one side of the stage.
    for idx in range(5):
        t = idx / 4.0
        angle = math.pi * t
        x = -700.0 + 1400.0 * t
        z = 240.0 + 460.0 * math.sin(angle)
        spawn(subsystem, SPHERE_SRC, (x, 620, z), (1.0, 1.0, 1.0), "sun-arc-%d" % idx, sink,
              material=mats["Sun"])
        label = ("SUNRISE", "MORNING", "NOON", "AFTERNOON", "SUNSET")[idx]
        sign(subsystem, label, (x, 480, z + 110), "sun-arc-label-%d" % idx, sink, 15)
    sign(subsystem, "SUN RISES IN EAST / SETS IN WEST - JD %.1f" % DEMO_JULIAN_DAY,
         (0, 900, 180), "arc-title", sink, 22)

    # Observation deck: altitude / rise-set azimuth tied to the subsolar point.
    solar_diurnal_panel(subsystem, (-1450.0, -200.0, 210.0), 300.0, mats, sink)
    player_start(subsystem, sink)


def fill_earth_moon(subsystem, earth_path, mats, sink):
    earth_center = (0.0, 0.0, 430.0)
    spawn(subsystem, earth_path, earth_center, (4.0, 4.0, 4.0), "shared-earth", sink,
          rotation=(-AXIAL_TILT, 0, 0), material=pick(mats, "EarthTextured", "Ocean"))
    reference_planes(subsystem, earth_center, 300.0, mats, sink)
    earth_graticule(subsystem, earth_center, 200.0, mats, sink)
    spawn(subsystem, SPHERE_SRC, (1300, 0, 820), (6.0, 6.0, 6.0), "sun", sink, material=mats["Sun"])
    light(subsystem, unreal.DirectionalLight, (1300, 0, 820), (-30, 180, 0), "sun-light", sink, intensity=8.0)
    light(subsystem, unreal.SkyLight, (0, 0, 600), (0, 0, 0), "skylight", sink, intensity=1.0)

    # Eight moon positions; the same sphere mesh with one shared moon material.
    orbit_radius = 620.0
    for idx in range(8):
        angle = 2.0 * math.pi * idx / 8.0
        x = earth_center[0] + orbit_radius * math.cos(angle)
        y = earth_center[1] + orbit_radius * math.sin(angle)
        spawn(subsystem, earth_path, (x, y, earth_center[2]), (1.1, 1.1, 1.1),
              "moon-phase-%d" % idx, sink, material=pick(mats, "MoonTextured", "Moon"))
        beam(subsystem, earth_center, (x, y, earth_center[2]), 0.028, "orbit-ray-%d" % idx,
             sink, mats["Bench"])
    sign(subsystem, "EARTH-MOON - 8 PHASES / AXIAL TILT 23.44 DEG", (0, -800, 300), "title", sink, 22)
    sign(subsystem, "TIDES FROM SUN+EARTH+MOON GRAVITY", (0, 900, 300), "tide", sink, 20)
    player_start(subsystem, sink)


def fill_solar_system(subsystem, earth_path, mats, sink):
    sun_pos = (0.0, 0.0, 500.0)
    spawn(subsystem, SPHERE_SRC, sun_pos, (9.0, 9.0, 9.0), "sun", sink, material=mats["Sun"])
    # All planetary orbits lie on the ecliptic; one shared ring makes that visible.
    reference_planes(subsystem, sun_pos, 1720.0, mats, sink, with_axis=False)
    light(subsystem, unreal.DirectionalLight, sun_pos, (-45, 20, 0), "sun-light", sink, intensity=7.0)
    light(subsystem, unreal.SkyLight, (0, 0, 600), (0, 0, 0), "skylight", sink, intensity=1.0)

    orbit_segments = 40
    for planet_idx, (name, au, radius, _color) in enumerate(PLANETS):
        # Compressed layout: sqrt(AU) keeps inner planets readable and outer ones on stage.
        distance = 420.0 + 300.0 * math.sqrt(au)
        angle = planet_idx * 2.0 * math.pi / len(PLANETS)
        x = sun_pos[0] + distance * math.cos(angle)
        y = sun_pos[1] + distance * math.sin(angle)
        scale = min(2.6, max(0.55, radius * 0.55))
        mesh_path = earth_path if name == "Earth" else SPHERE_SRC
        material = pick(mats, "EarthTextured", "Ocean") if name == "Earth" else mats["Planet" + name]
        tilt = (-AXIAL_TILT, 0, 0) if name == "Earth" else None
        spawn(subsystem, mesh_path, (x, y, sun_pos[2]), (scale, scale, scale),
              "planet-" + name.lower(), sink, rotation=tilt, material=material)
        # Real orbit is a closed concentric ring on the ecliptic, not a spoke
        # from the sun to the planet.
        for seg in range(orbit_segments):
            a = 2.0 * math.pi * seg / orbit_segments
            b = 2.0 * math.pi * (seg + 1) / orbit_segments
            pa = (sun_pos[0] + distance * math.cos(a), sun_pos[1] + distance * math.sin(a), sun_pos[2])
            pb = (sun_pos[0] + distance * math.cos(b), sun_pos[1] + distance * math.sin(b), sun_pos[2])
            beam(subsystem, pa, pb, 0.012, "orbit-%s-%02d" % (name.lower(), seg), sink, mats["Bench"])
        sign(subsystem, "%s %.2fAU" % (name.upper(), au), (x, y, sun_pos[2] + 190),
             "planet-label-" + name.lower(), sink, 13)
    sign(subsystem, "SOLAR SYSTEM - EIGHT PLANETS / SHARED EARTH ASSET", (0, -1300, 320),
         "title", sink, 24)
    sign(subsystem, "KEPLER M = E - e sin(E) - DEMO SCALE", (0, 1300, 320), "kepler", sink, 18)
    player_start(subsystem, sink)


def main():
    sink = []
    with MAP_INDEX.open(encoding="utf-8") as handle:
        entries = json.load(handle)["entries"]
    wanted = {"school", "sun-earth", "earth-moon", "solar-system"}
    targets = [entry for entry in entries if entry["entry_point_id"] in wanted]

    earth_path, mats = make_shared_assets(sink)
    if not earth_path:
        log("FATAL: shared earth asset missing", sink)
        REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
        return 1

    subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

    for entry in targets:
        asset_path = entry["level_asset"]
        entry_id = entry["entry_point_id"]
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            log("SKIP missing map %s" % asset_path, sink)
            continue
        log("SPECIAL %s -> %s" % (entry_id, asset_path), sink)
        try:
            level_editor.load_level(asset_path)
            clear_filler(subsystem, sink)
            if entry_id == "school":
                fill_school(subsystem, earth_path, mats, sink)
            elif entry_id == "sun-earth":
                fill_sun_earth(subsystem, earth_path, mats, sink)
            elif entry_id == "earth-moon":
                fill_earth_moon(subsystem, earth_path, mats, sink)
            elif entry_id == "solar-system":
                fill_solar_system(subsystem, earth_path, mats, sink)
            level_editor.save_current_level()
            total = len(subsystem.get_all_level_actors())
            log("  filled %s (actors=%d)" % (asset_path, total), sink)
        except Exception as exc:  # noqa: BLE001
            log("  ERROR %s: %s" % (entry_id, exc), sink)

    REPORT.write_text("\n".join(sink) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
