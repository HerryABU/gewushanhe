#!/usr/bin/env python3
"""Read-only probe of UE 5.8 Python APIs needed to fill entry levels with a visible scene."""
import unreal
from pathlib import Path

CLASSES = [
    "EditorActorSubsystem", "EditorLevelLibrary", "LevelEditorSubsystem",
    "StaticMeshActor", "DirectionalLight", "SkyLight", "PlayerStart",
    "TextRenderActor", "ExponentialHeightFog", "SkyAtmosphere", "CameraActor",
    "PointLight", "Cylinder", "Cube", "Sphere", "RotatingMovementComponent",
]
ASSETS = [
    "/Engine/BasicShapes/Cube", "/Engine/BasicShapes/Cylinder",
    "/Engine/BasicShapes/Plane", "/Engine/BasicShapes/Sphere",
    "/Engine/BasicShapes/BasicShapeMaterial",
]


def main():
    lines = []
    for name in CLASSES:
        lines.append("class %s=%s" % (name, hasattr(unreal, name)))
    for path in ASSETS:
        lines.append("asset %s=%s" % (path, bool(unreal.load_asset(path))))
    for subsystem_name in ("EditorActorSubsystem", "LevelEditorSubsystem"):
        try:
            subsystem = unreal.get_editor_subsystem(getattr(unreal, subsystem_name))
            lines.append("subsystem %s=%s" % (subsystem_name, bool(subsystem)))
        except Exception as exc:  # noqa: BLE001
            lines.append("subsystem %s ERROR %s" % (subsystem_name, exc))
    try:
        subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        lines.append("spawn_actor_from_class=%s" % hasattr(subsystem, "spawn_actor_from_class"))
        lines.append("get_all_level_actors=%s" % hasattr(subsystem, "get_all_level_actors"))
    except Exception as exc:  # noqa: BLE001
        lines.append("EditorActorSubsystem ERROR %s" % exc)

    out = Path(unreal.Paths.project_dir()) / "Saved" / "probe-scene-api.txt"
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
