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
EARTH_DAYNIGHT_MAT = "/Game/models/materials/M-astro-earth-daynight"
MOON_TEXTURED_MAT = "/Game/models/materials/M-astro-moon-textured"
COLORS = {
    "Ocean": (0.06, 0.28, 0.62, 1.0),
    "Land": (0.16, 0.44, 0.18, 1.0),
    "Sun": (1.0, 0.72, 0.16, 1.0),
    "SunCorona": (1.0, 0.42, 0.06, 0.42),
    "Moon": (0.68, 0.68, 0.66, 1.0),
    "Subsolar": (0.92, 0.12, 0.10, 1.0),
    "SubsolarDot": (1.00, 0.05, 0.03, 1.0),  # unlit flat red dot, no glass specular
    "SubsolarHalo": (1.00, 0.34, 0.10, 0.35),
    "Chalkboard": (0.05, 0.18, 0.10, 1.0),
    "Desk": (0.48, 0.32, 0.18, 1.0),
    "Bench": (0.34, 0.38, 0.42, 1.0),
    "Ecliptic": (0.85, 0.70, 0.22, 1.0),   # gold: Earth's orbital plane
    "Equator": (0.20, 0.72, 0.86, 1.0),    # cyan: Earth's equatorial plane
    "EclipticFill": (0.95, 0.78, 0.25, 0.18),  # translucent gold plane
    "EquatorFill": (0.25, 0.78, 0.95, 0.18),   # translucent cyan plane
    "GroundSky": (0.004, 0.020, 0.160, 1.0),  # unlit two-sided sky dome
    "GroundTerrain": (0.26, 0.30, 0.24, 1.0),  # land plane reaching the skyline
    "SunPath": (1.00, 0.86, 0.46, 1.0),        # unlit hourly sun-path markers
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

# Revolution / subsolar-point stage. These values are mirrored as constexpr in
# gwsastronomygamemode.cpp; keep both in sync. Month phase: 3=spring equinox,
# 6=summer solstice, 9=autumn equinox, 12=winter solstice.
REV_SUN = (-4200.0, 0.0, 520.0)
REV_ORBIT_A = 1500.0
REV_ORBIT_B = 1380.0
REV_EARTH_RADIUS = 190.0

# Ground-observation stage: a flat deck far from the orbit where a gnomon's
# shadow tracks a sun that rises in the east and sets in the west. Mirrored in
# gwsastronomygamemode.cpp (GROUND_ORIGIN / GROUND_RADIUS).
GROUND_ORIGIN = (2600.0, 2600.0, 520.0)
GROUND_RADIUS = 620.0
# Sky dome AND land plane radius: matching them makes the horizon seamless, so
# the visible sky is one dome instead of half a dome over a grey void.
GROUND_SKY_RADIUS = 3000.0
GNOMON_HEIGHT = 260.0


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


def make_material(path, color, sink, emissive=False, corona=False, translucent=False,
                  unlit=False, two_sided=False):
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        mat = unreal.load_asset(path)
        # Existing unlit assets may have been created before the emissive
        # connection was added (unlit shading reads Emissive, not BaseColor).
        if mat and (unlit or two_sided):
            lib = unreal.MaterialEditingLibrary
            colour = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector,
                                                    -420, -80)
            colour.set_editor_property("constant", unreal.LinearColor(*color))
            try:
                if unlit:
                    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
                    lib.connect_material_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
                if two_sided:
                    mat.set_editor_property("two_sided", True)
                lib.recompile_material(mat)
                unreal.EditorAssetLibrary.save_asset(path)
            except Exception as exc:  # noqa: BLE001
                log("  existing material repair skipped for %s: %s" % (path, exc), sink)
        return mat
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
    if corona:
        # Additive translucent glow for the sun's corona (matches the HTML
        # sunGlow sphere: additive blend, no depth write).
        try:
            mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
            alpha = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -420, 300)
            alpha.set_editor_property("r", color[3] if len(color) > 3 else 0.4)
            lib.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
        except Exception as exc:  # noqa: BLE001
            log("  corona blend skipped for %s: %s" % (path, exc), sink)
    if unlit:
        # Subsolar marker must read as a flat red dot, not a lit/glass bead.
        try:
            mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        except Exception as exc:  # noqa: BLE001
            log("  unlit shading skipped for %s: %s" % (path, exc), sink)
    if two_sided:
        try:
            mat.set_editor_property("two_sided", True)
        except Exception as exc:  # noqa: BLE001
            log("  two-sided skipped for %s: %s" % (path, exc), sink)
    if translucent:
        # Filled reference planes: see through them from both sides, and do
        # not let them occlude / shade the globe. Shadow casting is disabled
        # on the actor side as well.
        try:
            mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
            mat.set_editor_property("two_sided", True)
            alpha = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -420, 300)
            alpha.set_editor_property("r", color[3] if len(color) > 3 else 0.2)
            lib.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
        except Exception as exc:  # noqa: BLE001
            log("  translucent blend skipped for %s: %s" % (path, exc), sink)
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

    mats = {name: make_material(MAT_PREFIX + kebab(name), color, sink,
                                emissive=(name in ("Sun", "SubsolarDot", "GroundSky", "SunPath")),
                                corona=(name == "SunCorona"),
                                translucent=name.endswith("Fill"),
                                unlit=(name in ("SubsolarDot", "GroundSky", "SunPath")),
                                two_sided=(name == "GroundSky"))
            for name, color in COLORS.items()}
    for _name, _au, _radius, color in PLANETS:
        key = "Planet" + _name
        mats[key] = make_material(MAT_PREFIX + kebab(key), color, sink)
    textured = [("EarthTextured", EARTH_TEXTURED_MAT),
                ("EarthDayNight", EARTH_DAYNIGHT_MAT),
                ("MoonTextured", MOON_TEXTURED_MAT)]
    # Eight-planet textured materials produced by import-planet-textures.py.
    for _name in ("Mercury", "Venus", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"):
        textured.append((_name + "Textured", "/Game/models/materials/M-astro-" + _name.lower() + "-textured"))
    for label, path in textured:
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
    # Every filler mesh can be animated by the astronomy GameMode. Static
    # mobility keeps the transform in the actor list but does NOT update the
    # rendered transform / dynamic lighting, which looks like "bound but dead".
    try:
        comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    except Exception as exc:  # noqa: BLE001
        log("  mobility skipped: %s" % exc, sink)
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
        comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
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
            comp = actor.get_editor_property(key)
            comp.set_editor_property("intensity", intensity)
            # Stationary lights do not produce runtime dynamic lighting on
            # movable objects. The sun must be Movable for the moving earth.
            comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
        except Exception as exc:  # noqa: BLE001
            log("  intensity/mobility skipped: %s" % exc, sink)
    actor.set_editor_property("tags", [unreal.Name(TAG), unreal.Name(tag)])
    return actor


def lock_exposure(subsystem, sink, brightness=1.0):
    """Unbound post-process volume with a FIXED exposure.

    Without this, auto exposure (range -10..20 EV) sees the near-black space
    behind the earth and cranks exposure up, blowing a lit earth into a white
    ball. Pinning min==max makes brightness depend only on the real lights, so
    the sun PointLight can honestly shade the day side and leave night dark.
    """
    ppv = subsystem.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    if not ppv:
        return None
    try:
        ppv.set_editor_property("unbound", True)
        settings = ppv.get_editor_property("settings")
        settings.set_editor_property("auto_exposure_min_brightness", brightness)
        settings.set_editor_property("auto_exposure_max_brightness", brightness)
        settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
        settings.set_editor_property("bloom_intensity", 0.25)
        ppv.set_editor_property("settings", settings)
        log("  locked exposure EV=%.2f (unbound PPV)" % brightness, sink)
    except Exception as exc:  # noqa: BLE001
        log("  exposure lock skipped: %s" % exc, sink)
    ppv.set_editor_property("tags", [unreal.Name(TAG), unreal.Name("exposure-lock")])
    return ppv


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
    try:
        comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
        # Decorative beams (orbit rings, graticule, obliquity outlines) must
        # not paint dark stripes on the globe when the sun PointLight moves.
        comp.set_editor_property("cast_shadow", False)
    except Exception as exc:  # noqa: BLE001
        log("  beam flags skipped: %s" % exc, sink)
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
    the same sign as the earth actor (roll = +AXIAL_TILT), so every line stays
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
        # Roll by +AXIAL_TILT, identical to reference_planes' tilted ring.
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


def revolution_earth_position(month):
    """Elliptic orbit point for month 3..15 (3=spring equinox, 6=summer solstice)."""
    phi = (month - 3.0) / 12.0 * 2.0 * math.pi
    return (REV_SUN[0] + REV_ORBIT_A * math.cos(phi),
            REV_SUN[1] - REV_ORBIT_B * math.sin(phi),
            REV_SUN[2])


def add_revolution_stage(subsystem, earth_path, mats, sink):
    """Sun-centred revolution stage with a moving subsolar point.

    Mirrors the reference page: elliptic orbit, four seasonal markers, a
    graticule earth whose axis keeps pointing the same way, a red subsolar
    marker and the direct sun ray. The runtime GameMode moves the earth,
    marker and ray, and offers top / side / follow-camera views. All runtime
    actors carry a rev- tag so they can be found and attached to the earth.
    """
    tilt = math.radians(AXIAL_TILT)

    spawn(subsystem, SPHERE_SRC, REV_SUN, (9.0, 9.0, 9.0), "rev-sun", sink, material=mats["Sun"])
    # Emissive corona: a larger additive-translucent shell gives the sun a
    # glowing-body look (matches the HTML sunGlow). No PointLight is duplicated.
    spawn(subsystem, SPHERE_SRC, REV_SUN, (12.6, 12.6, 12.6), "rev-sun-corona", sink,
          material=mats.get("SunCorona", mats["Sun"]))
    sign(subsystem, "SUN / REVOLUTION CENTRE (ROTATING)",
         (REV_SUN[0], REV_SUN[1], REV_SUN[2] + 560), "rev-sun-sign", sink, 20)
    # Orbital tracer: a bright bead that runs along the ring with the earth.
    spawn(subsystem, SPHERE_SRC, revolution_earth_position(3.0), (1.1, 1.1, 1.1),
          "rev-orbit-tracer", sink, material=mats["Subsolar"])

    segments = 48
    for idx in range(segments):
        a = 2.0 * math.pi * idx / segments
        b = 2.0 * math.pi * (idx + 1) / segments
        pa = (REV_SUN[0] + REV_ORBIT_A * math.cos(a),
              REV_SUN[1] - REV_ORBIT_B * math.sin(a), REV_SUN[2])
        pb = (REV_SUN[0] + REV_ORBIT_A * math.cos(b),
              REV_SUN[1] - REV_ORBIT_B * math.sin(b), REV_SUN[2])
        beam(subsystem, pa, pb, 0.030, "rev-orbit-%02d" % idx, sink, mats["Ecliptic"])

    season_marks = ((3.0, "SPRING EQUINOX"), (6.0, "SUMMER SOLSTICE"),
                    (9.0, "AUTUMN EQUINOX"), (12.0, "WINTER SOLSTICE"))
    for month, label in season_marks:
        pos = revolution_earth_position(month)
        dx, dy = pos[0] - REV_SUN[0], pos[1] - REV_SUN[1]
        norm = math.hypot(dx, dy)
        outward = 320.0
        sign(subsystem, label,
             (REV_SUN[0] + dx / norm * (REV_ORBIT_A + outward),
              REV_SUN[1] + dy / norm * (REV_ORBIT_B + outward), REV_SUN[2] + 120),
             "rev-term-%02d" % int(month), sink, 19)

    # The earth starts at the spring equinox. Axis roll=+AXIAL_TILT keeps its
    # north pole pointing +Y, so summer solstice (earth at -Y) faces the sun.
    start = revolution_earth_position(3.0)

    # Obliquity planes belong to the EARTH (as in the reference HTML, where
    # they are children of earthGroup), not to the sun. Two small flat frames
    # centred on the globe: gold = ecliptic, cyan = equator tilted 23.44 deg.
    # GameMode moves them with the earth every frame (rev-ecliptic-/equator-).
    orect = 480.0

    def orect_edges(pts, mat, tag):
        for i in range(4):
            beam(subsystem, pts[i], pts[(i + 1) % 4], 0.030,
                 "%s-%d" % (tag, i), sink, mat)

    def orect_fill(center, rotation, mat, tag):
        # Engine Plane is 100x100 in local XY; scale it to the same footprint
        # as the outline rectangle. Translucent material + cast_shadow=False
        # makes this a teaching aid, not a physical occluder.
        actor = spawn(subsystem, PLANE, center,
                      (orect * 2.0 / 100.0, orect * 0.84 / 100.0, 1.0),
                      tag, sink, rotation=rotation, material=mat)
        if actor:
            try:
                actor.get_editor_property("static_mesh_component").set_editor_property(
                    "cast_shadow", False)
            except Exception as exc:  # noqa: BLE001
                log("  fill shadow skipped: %s" % exc, sink)
        return actor

    ex, ey, ez = start
    ecl_pts = [(ex - orect, ey - orect * 0.42, ez), (ex + orect, ey - orect * 0.42, ez),
               (ex + orect, ey + orect * 0.42, ez), (ex - orect, ey + orect * 0.42, ez)]
    orect_edges(ecl_pts, mats["Ecliptic"], "rev-ecliptic-r")
    orect_fill((ex, ey, ez), (0.0, 0.0, 0.0), mats["EclipticFill"], "rev-ecliptic-r-fill")
    eq_pts = []
    for px, py, pz in ecl_pts:
        dy, dz = py - ey, pz - ez
        eq_pts.append((px, ey + dy * math.cos(tilt) - dz * math.sin(tilt),
                       ez + dy * math.sin(tilt) + dz * math.cos(tilt)))
    orect_edges(eq_pts, mats["Equator"], "rev-equator-r")
    # UE roll +AXIAL_TILT reproduces the same X-axis rotation used for eq_pts.
    orect_fill((ex, ey, ez), (AXIAL_TILT, 0.0, 0.0), mats["EquatorFill"], "rev-equator-r-fill")
    sign(subsystem, "OBLIQUITY 23.44 DEG - GOLD ECLIPTIC / CYAN EQUATOR",
         (ex, ey, ez + 560), "rev-obliquity", sink, 17)

    # The globe uses the normal LIT earth texture: the sun is a real emissive
    # body plus a PointLight at the sun centre, so the day side is shaded by
    # real light and the night side falls dark. Exposure is locked (see
    # lock_exposure) so the lit side reads naturally instead of blowing out.
    spawn(subsystem, earth_path, start, (3.8, 3.8, 3.8), "rev-earth", sink,
          rotation=(AXIAL_TILT, 0, 0), material=pick(mats, "EarthTextured", "Ocean"))

    surface = REV_EARTH_RADIUS + 3.0

    def local_point(lat_deg, lon_deg, scale=1.0):
        lat, lon = math.radians(lat_deg), math.radians(lon_deg)
        x = surface * scale * math.cos(lat) * math.cos(lon)
        y = surface * scale * math.cos(lat) * math.sin(lon)
        z = surface * scale * math.sin(lat)
        # Roll by +AXIAL_TILT, matching the earth actor's rotation.
        y2 = y * math.cos(tilt) + z * math.sin(tilt)
        z2 = -y * math.sin(tilt) + z * math.cos(tilt)
        return (start[0] + x, start[1] + y2, start[2] + z2)

    parallels = (("equator", 0.0, "GraticuleEquator"),
                 ("tropic-north", AXIAL_TILT, "GraticuleTropic"),
                 ("tropic-south", -AXIAL_TILT, "GraticuleTropic"),
                 ("polar-north", 90.0 - AXIAL_TILT, "GraticulePolar"),
                 ("polar-south", -(90.0 - AXIAL_TILT), "GraticulePolar"))
    for tag_name, lat_deg, mat_key in parallels:
        for idx in range(24):
            a = 360.0 * idx / 24.0
            b = 360.0 * (idx + 1) / 24.0
            beam(subsystem, local_point(lat_deg, a), local_point(lat_deg, b),
                 0.020, "rev-graticule-%s-%02d" % (tag_name, idx), sink, mats.get(mat_key))
    for lon_deg in range(0, 360, 45):
        for idx in range(12):
            a = -90.0 + 180.0 * idx / 12.0
            b = -90.0 + 180.0 * (idx + 1) / 12.0
            beam(subsystem, local_point(a, lon_deg), local_point(b, lon_deg),
                 0.014, "rev-meridian-%03d-%02d" % (lon_deg, idx), sink, mats.get("Meridian"))

    label_text = (("equator", 0.0, "EQUATOR"),
                  ("tropic-north", AXIAL_TILT, "TROPIC OF CANCER"),
                  ("tropic-south", -AXIAL_TILT, "TROPIC OF CAPRICORN"),
                  ("polar-north", 90.0 - AXIAL_TILT, "ARCTIC CIRCLE"),
                  ("polar-south", -(90.0 - AXIAL_TILT), "ANTARCTIC CIRCLE"))
    for tag_name, lat_deg, text in label_text:
        sign(subsystem, text, local_point(lat_deg, 180.0, 1.16),
             "rev-label-" + tag_name, sink, 14)

    axis_half = REV_EARTH_RADIUS * 1.45
    axis_dir = (0.0, math.sin(tilt), math.cos(tilt))
    beam(subsystem, tuple(start[i] - axis_half * axis_dir[i] for i in range(3)),
         tuple(start[i] + axis_half * axis_dir[i] for i in range(3)),
         0.055, "rev-earth-axis", sink, mats["Moon"])

    sun_dx, sun_dy, sun_dz = REV_SUN[0] - start[0], REV_SUN[1] - start[1], REV_SUN[2] - start[2]
    sun_norm = math.sqrt(sun_dx * sun_dx + sun_dy * sun_dy + sun_dz * sun_dz)
    subsolar = tuple(start[i] + (REV_EARTH_RADIUS + 2.0) * (REV_SUN[i] - start[i]) / sun_norm
                     for i in range(3))
    # Subsolar marker: a tiny unlit flat-looking dot + a thin direct ray.
    # No halo, no lit sphere: the old 0.55 lit sphere read as a pink glass bead.
    spawn(subsystem, SPHERE_SRC, subsolar, (0.25, 0.25, 0.25),
          "rev-subsolar", sink, material=mats["SubsolarDot"])
    beam(subsystem, REV_SUN, subsolar, 0.07, "rev-direct-ray", sink, mats["Subsolar"])
    sign(subsystem, "SUBSOLAR POINT (RED MARKER)",
         (subsolar[0] - 120, subsolar[1] - 220, subsolar[2] + 150),
         "rev-subsolar-sign", sink, 16)
    sign(subsystem, "REVOLUTION STAGE - MONTH SLIDER / TOP / SIDE / FOLLOW VIEWS",
         (REV_SUN[0], REV_SUN[1] + REV_ORBIT_B + 520, REV_SUN[2] + 220),
         "rev-stage-title", sink, 21)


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


def add_ground_observation_stage(subsystem, mats, sink):
    """Dynamic ground view: horizon compass, gnomon, moving sun and shadow.

    The GameMode animates ground-sun / ground-shadow / ground-readout from the
    current subsolar declination and an animated local hour, so the sun visibly
    rises in the east, climbs to noon altitude, and sets in the west while the
    gnomon shadow sweeps the opposite arc and changes length.
    """
    ox, oy, oz = GROUND_ORIGIN
    r = GROUND_RADIUS

    # Sky dome: the observer stands INSIDE this two-sided unlit sphere, so the
    # ground view is an actual horizon scene rather than an orbit overview.
    dome = spawn(subsystem, SPHERE_SRC, (ox, oy, oz),
                 (GROUND_SKY_RADIUS / 50.0, GROUND_SKY_RADIUS / 50.0, GROUND_SKY_RADIUS / 50.0),
                 "ground-sky", sink, material=mats["GroundSky"])
    if dome:
        try:
            dome.get_editor_property("static_mesh_component").set_editor_property(
                "cast_shadow", False)
        except Exception as exc:  # noqa: BLE001
            log("  sky dome shadow skipped: %s" % exc, sink)

    # Land plane out to the skyline. With only the 620-radius observation disc,
    # the inside of the sky sphere was visible past its rim, so the frame showed
    # a bright half-dome above a grey void - "only half the sky". The plane
    # radius equals the sky radius, so ground and sky meet exactly at the
    # horizon and the visible sky is one continuous dome.
    terrain = spawn(subsystem, CYLINDER, (ox, oy, oz - 10.0),
                    (GROUND_SKY_RADIUS / 50.0, GROUND_SKY_RADIUS / 50.0, 0.06),
                    "ground-terrain", sink, material=mats.get("GroundTerrain"))
    if terrain:
        try:
            terrain.get_editor_property("static_mesh_component").set_editor_property(
                "cast_shadow", False)
        except Exception as exc:  # noqa: BLE001
            log("  terrain shadow skipped: %s" % exc, sink)

    # Horizon ring (32 segments) on the observation deck.
    segments = 32
    for idx in range(segments):
        a = 2.0 * math.pi * idx / segments
        b = 2.0 * math.pi * (idx + 1) / segments
        pa = (ox + r * math.cos(a), oy + r * math.sin(a), oz)
        pb = (ox + r * math.cos(b), oy + r * math.sin(b), oz)
        beam(subsystem, pa, pb, 0.024, "ground-horizon-%02d" % idx, sink, mats.get("Moon"))

    # Cardinal + intercardinal marks: +Y north, +X east (azimuth clockwise
    # from north). TextRender's default font is Latin-only, so the deck carries
    # big Latin letters while the Chinese names live in the Slate legend. The
    # GameMode turns every one of these to face the camera each frame - with the
    # authored yaw they were edge-on and effectively invisible.
    diagonal = 0.70710678
    for label, dx, dy, tag, size, z in (
            ("N", 0.0, 1.0, "north", 42, 175),
            ("NE", diagonal, diagonal, "northeast", 26, 140),
            ("E", 1.0, 0.0, "east", 42, 155),
            ("SE", diagonal, -diagonal, "southeast", 26, 120),
            ("S", 0.0, -1.0, "south", 42, 155),
            ("SW", -diagonal, -diagonal, "southwest", 26, 120),
            ("W", -1.0, 0.0, "west", 42, 155),
            ("NW", -diagonal, diagonal, "northwest", 26, 140)):
        px, py = ox + dx * (r + 78), oy + dy * (r + 78)
        spawn(subsystem, SPHERE_SRC, (px, py, oz), (0.8, 0.8, 0.8),
              "ground-dir-" + tag, sink, material=mats.get("Moon"))
        sign(subsystem, label, (px, py, oz + z), "ground-dir-label-" + tag, sink, size)
        # Radial spoke from the gnomon to the ring, so the bearing is readable
        # even when the letter is hidden behind the horizon ring.
        beam(subsystem, (ox, oy, oz), (px, py, oz), 0.018,
             "ground-spoke-" + tag, sink, mats.get("GraticulePolar"))

    # Pale circular deck makes the dark gnomon shadow readable. Cylinder is
    # radius 50 / height 100, so scale 12 gives the same radius as the horizon.
    deck = spawn(subsystem, CYLINDER, (ox, oy, oz - 4.0), (12.0, 12.0, 0.08),
                 "ground-deck", sink, material=mats.get("Moon"))
    if deck:
        try:
            deck.get_editor_property("static_mesh_component").set_editor_property(
                "cast_shadow", False)
        except Exception as exc:  # noqa: BLE001
            log("  deck shadow skipped: %s" % exc, sink)

    # Gnomon: a vertical post at the deck centre. Cube is 100 tall, so scale Z
    # by GNOMON_HEIGHT/100 and keep X/Y thin.
    spawn(subsystem, CUBE, (ox, oy, oz + GNOMON_HEIGHT / 2.0),
          (0.16, 0.16, GNOMON_HEIGHT / 100.0), "ground-gnomon", sink, material=mats.get("Moon"))
    spawn(subsystem, SPHERE_SRC, (ox, oy, oz), (0.9, 0.9, 0.9),
          "ground-base", sink, material=mats.get("Moon"))

    # Moving sun and shadow are placed each frame by the GameMode.
    spawn(subsystem, SPHERE_SRC, (ox + r, oy, oz + r), (2.2, 2.2, 2.2),
          "ground-sun", sink, material=mats["Sun"])
    spawn(subsystem, CUBE, (ox, oy, oz + 11.0), (1.0, 0.70, 0.22),
          "ground-shadow", sink, material=mats.get("Chalkboard"))

    # Daily sun-path markers, one per hour. The GameMode puts each dot at the
    # sun's real position for that hour, so the arc visibly tilts and shifts
    # north/south of the east-west line as latitude and season change - the sun
    # only rises due east at the equinoxes.
    for hour in range(25):
        spawn(subsystem, SPHERE_SRC, (ox + r * 0.94, oy, oz), (0.45, 0.45, 0.45),
              "ground-path-%02d" % hour, sink, material=mats["SunPath"])

    # Rise / noon / set guides. The GameMode re-aims these when latitude or
    # season changes, so students can compare latitudes on the same deck.
    beam(subsystem, (ox, oy, oz), (ox + r, oy, oz), 0.030,
         "ground-rise-ray", sink, mats.get("GraticuleEquator"))
    beam(subsystem, (ox, oy, oz), (ox, oy, oz + r), 0.030,
         "ground-noon-ray", sink, mats["Subsolar"])
    beam(subsystem, (ox, oy, oz), (ox - r, oy, oz), 0.030,
         "ground-set-ray", sink, mats.get("GraticulePolar"))
    sign(subsystem, "RISE", (ox + r + 40, oy, oz + 40), "ground-rise-label", sink, 18)
    sign(subsystem, "NOON", (ox, oy + 40, oz + r * 0.6), "ground-noon-label", sink, 18)
    sign(subsystem, "SET", (ox - r - 40, oy, oz + 40), "ground-set-label", sink, 18)
    sign(subsystem, "GROUND VIEW / 地面观察 - SUN RISE/SET + SHADOW",
         (ox, oy + r + 210, oz + 150), "ground-title", sink, 20)
    sign(subsystem, "TIME 06:00",
         (ox, oy - r - 150, oz + 40), "ground-readout", sink, 18)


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
          rotation=(AXIAL_TILT, 0, 0), material=pick(mats, "EarthTextured", "Ocean"))
    spawn(subsystem, SPHERE_SRC, (1180, -320, 260), (1.1, 1.1, 1.1), "model-sun", sink,
          material=mats["Sun"])
    beam(subsystem, (1180, -320, 260), (900, -320, 200), 0.06, "model-ray", sink, mats["Sun"])
    sign(subsystem, "SUN-EARTH MODEL -> astro.sun-earth", (1040, -560, 420), "model-sign", sink, 18)

    sun = light(subsystem, unreal.DirectionalLight, (0, 0, 900), (-52, 28, 0), "sun", sink, intensity=7.0)
    light(subsystem, unreal.SkyLight, (0, 0, 600), (0, 0, 0), "skylight", sink, intensity=2.4)
    sky(subsystem, sun, sink)
    player_start(subsystem, sink)


def fill_sun_earth(subsystem, earth_path, mats, sink):
    """Sun-earth map: a real emissive sun lighting a normally-lit earth."""
    # Physical setup: an emissive sun sphere (M-astro-sun) plus a PointLight at
    # the exact sun centre. The earth now uses the NORMAL lit texture, so the
    # hemisphere turned toward the sun is genuinely illuminated and the far
    # side stays dark. Auto exposure is pinned by lock_exposure(); otherwise
    # the black space around the earth made UE boost EV and bleach the globe.
    # With EV fixed at 1.0 this intensity gives a clear day side without clip.
    sun_light = light(subsystem, unreal.PointLight, REV_SUN, (0, 0, 0),
                      "sun-light", sink, intensity=26000.0)
    if sun_light:
        try:
            comp = sun_light.get_editor_property("light_component")
            comp.set_editor_property("attenuation_radius", 12000.0)
            comp.set_editor_property("source_radius", 90.0)
            comp.set_editor_property("cast_shadows", True)
        except Exception as exc:  # noqa: BLE001
            log("  point light tuning skipped: %s" % exc, sink)
    light(subsystem, unreal.SkyLight, REV_SUN, (0, 0, 0), "skylight", sink, intensity=0.12)
    lock_exposure(subsystem, sink, brightness=1.0)
    add_revolution_stage(subsystem, earth_path, mats, sink)
    add_ground_observation_stage(subsystem, mats, sink)
    player_start(subsystem, sink)


def fill_earth_moon(subsystem, earth_path, mats, sink):
    earth_center = (0.0, 0.0, 430.0)
    spawn(subsystem, earth_path, earth_center, (4.0, 4.0, 4.0), "shared-earth", sink,
          rotation=(AXIAL_TILT, 0, 0), material=pick(mats, "EarthTextured", "Ocean"))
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
        # Textured materials first, solid-colour fallback if the import script
        # has not been run. Keeps the map readable without external assets.
        material = pick(mats, name + "Textured", "Planet" + name)
        tilt = (AXIAL_TILT, 0, 0) if name == "Earth" else None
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
