#!/usr/bin/env python3
"""Report runtime mobility of the actors the astronomy GameMode animates.

Static mobility is the classic cause of "logs move but the viewport does not":
UE does not update rendered transforms / dynamic lighting for static components.
"""
import unreal

PROJECT = unreal.Paths.project_dir()
REPORT = PROJECT + "Saved/probe-dynamic-mobility.txt"
LEVEL = "/Game/geo/astronomy/sun-earth/L-sun-earth"
WANTED = (
    "rev-earth", "rev-sun", "rev-sun-corona", "rev-subsolar", "rev-direct-ray",
    "rev-graticule-equator-00", "rev-meridian-000-00", "rev-earth-axis",
    "rev-ecliptic-r-0", "rev-equator-r-0", "ground-sun", "ground-shadow",
    "sun-light", "skylight",
)


def main():
    lines = []
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    editor.load_level(LEVEL)
    for actor in actors.get_all_level_actors():
        tags = [str(t) for t in actor.get_editor_property("tags")]
        hits = [w for w in WANTED if w in tags]
        if not hits:
            continue
        comps = []
        for prop in ("static_mesh_component", "light_component", "point_light_component",
                     "directional_light_component", "sky_light_component"):
            try:
                comp = actor.get_editor_property(prop)
            except Exception:  # noqa: BLE001
                continue
            if comp:
                try:
                    mobility = str(comp.get_editor_property("mobility"))
                except Exception as exc:  # noqa: BLE001
                    mobility = "ERR:%s" % exc
                comps.append("%s=%s" % (prop, mobility))
        try:
            loc = actor.get_actor_location()
            loc_s = "(%.0f,%.0f,%.0f)" % (loc.x, loc.y, loc.z)
        except Exception:  # noqa: BLE001
            loc_s = "?"
        lines.append("%-22s loc=%-18s %s" % (",".join(hits), loc_s, " ".join(comps)))
    text = "\n".join(sorted(lines)) + "\n"
    with open(REPORT, "w", encoding="utf-8") as handle:
        handle.write(text)
    print(text)


if __name__ == "__main__":
    main()
