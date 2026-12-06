#!/usr/bin/env python3
"""Locate the earth texture poles on the BasicShapes sphere by UV.V extremes."""
import unreal

OUT = unreal.Paths.project_dir() + "Saved/probe-sphere-uv.txt"
lines = []
for path in ("/Engine/BasicShapes/Sphere", "/Game/models/environment/SM-earth"):
    mesh = unreal.load_asset(path)
    lines.append("MESH %s" % path)
    if not mesh:
        continue
    md = mesh.get_static_mesh_description(0)
    count = md.get_vertex_instance_count()
    lines.append("  vertex_instances=%d vertices=%d" % (count, md.get_vertex_count()))
    buckets = {"v0": [], "v1": [], "mid": []}
    for idx in range(count):
        try:
            vi_id = unreal.VertexInstanceID(idx)
            uv = md.get_vertex_instance_uv(vi_id, 0)
            vid = md.get_vertex_instance_vertex(vi_id)
            pos = md.get_vertex_position(vid)
        except Exception as exc:  # noqa: BLE001
            lines.append("  idx %d failed: %s" % (idx, exc))
            break
        item = (round(pos.x, 3), round(pos.y, 3), round(pos.z, 3),
                round(uv.x, 3), round(uv.y, 3))
        if uv.y < 0.05:
            buckets["v0"].append(item)
        elif uv.y > 0.95:
            buckets["v1"].append(item)
        elif abs(uv.y - 0.5) < 0.05:
            buckets["mid"].append(item)
    for key in ("v0", "v1", "mid"):
        rows = buckets[key]
        lines.append("  %s count=%d sample=%s" % (key, len(rows), rows[:8]))
with open(OUT, "w", encoding="utf-8") as handle:
    handle.write("\n".join(lines) + "\n")
print("\n".join(lines))
