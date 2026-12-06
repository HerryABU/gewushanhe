"""List every actor in a level (class / label / tags) for scene forensics.

The filler script only owns tagged actors, so engine defaults (height fog, sky
atmosphere, post-process volumes) are invisible in its reports - yet they are
exactly what washes the sky out to pale blue.

Usage: UnrealEditor-Cmd <uproject> -run=pythonscript -script=probe-level-actors.py
"""

import unreal

LEVEL = "/Game/geo/astronomy/sun-earth/L-sun-earth"
OUT = unreal.Paths.project_saved_dir() + "probe-level-actors.txt"

level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_editor.load_level(LEVEL)

lines = ["LEVEL %s" % LEVEL]
classes = {}
for actor in actor_subsystem.get_all_level_actors():
    class_name = actor.get_class().get_name()
    classes[class_name] = classes.get(class_name, 0) + 1
    lines.append("%-32s | %-40s | %s" % (
        class_name, actor.get_actor_label(), sorted(str(t) for t in actor.tags)))
lines.append("")
lines.append("CLASS COUNTS")
for name in sorted(classes):
    lines.append("  %-32s %d" % (name, classes[name]))

with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
unreal.log("probe-level-actors wrote %s (%d actors)" % (OUT, len(lines)))
