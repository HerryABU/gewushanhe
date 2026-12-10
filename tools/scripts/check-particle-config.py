#!/usr/bin/env python3
"""Self-check for particle configs against GwsParticleCore rules (req section 5).

Validates: four kinds present, area/full-body smoke duration >= each part
transition, and scalability caps. CI gate: exit 1 on violation.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FX = ROOT / "Content/fx"
KINDS = {"smoke-area", "smoke-fullbody", "light-ring", "light-vertical"}
CAPS = [8, 16, 32, 64]


def main() -> int:
    problems: list[str] = []
    configs: dict[str, dict] = {}
    for path in sorted(FX.glob("DT-particle-*.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        if "rules" in path.name:
            if data.get("scalability_caps") != CAPS:
                problems.append(f"{path.name}: scalability caps mismatch")
            continue
        kind = data.get("kind")
        if kind not in KINDS:
            problems.append(f"{path.name}: unknown kind {kind}")
        configs[kind] = data

    missing = KINDS - set(configs)
    if missing:
        problems.append(f"missing particle kinds: {sorted(missing)}")

    for kind in ("smoke-area", "smoke-fullbody"):
        if kind not in configs:
            continue
        cfg = configs[kind]
        duration = float(cfg.get("duration_seconds", 0))
        for binding in cfg.get("part_bindings", []):
            trans = float(binding.get("transition_seconds", 0))
            if duration + 1e-9 < trans:
                problems.append(f"{kind}: {binding.get('part')} duration {duration} < transition {trans}")

    area = configs.get("smoke-area")
    if area and len(area.get("part_bindings", [])) < 2:
        problems.append("smoke-area: only one binding (must cover changed parts, not just touch point)")

    if problems:
        print("PARTICLE CONFIG CHECK FAILED:")
        for p in problems:
            print("  -", p)
        return 1
    print(f"PARTICLE CONFIG OK ({len(KINDS)} kinds, {len(configs)} config files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
