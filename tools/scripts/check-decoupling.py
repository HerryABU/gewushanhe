#!/usr/bin/env python3
"""CI gate for pure-core decoupling (docs/architecture-pure-core.md).

Rule: except the physics-engine shell, gameplay logic must not depend on UE
frameworks. The pure core layer (public/core, private/core) must contain zero
UObject/Actor/Widget/Subsystem dependencies and zero reflection macros.

Exit 0 = compliant, 1 = violations found.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CORE_DIRS = (ROOT / "Source/gewushanhe/public/core", ROOT / "Source/gewushanhe/private/core")

# Headers that bind logic to the UE framework (not CoreMinimal value types).
FORBIDDEN_INCLUDES = (
    "GameFramework/", "Components/", "Engine/", "Widgets/", "Styling/",
    "Rendering/", "Blueprint", "Kismet/", "UObject/", "Subsystems/",
    "Camera/", "Animation/", "Materials/",
)
FORBIDDEN_MACROS = ("UCLASS", "USTRUCT", "UFUNCTION", "UPROPERTY", "UINTERFACE", "GENERATED_BODY")

# Physics-engine shells allowed to depend on UE (user exception: physics only).
PHYSICS_EXCEPTIONS = {"gwsexperimentbench.h", "gwsexperimentbench.cpp"}


def scan_file(path: Path, core: bool) -> list[str]:
    text = path.read_text(encoding="utf-8", errors="replace")
    problems: list[str] = []

    if core:
        for inc in FORBIDDEN_INCLUDES:
            if re.search(r'#include\s*[<"][^>"]*' + re.escape(inc), text):
                problems.append(f"{path.name}: forbidden include containing '{inc}'")
        for macro in FORBIDDEN_MACROS:
            if re.search(r'\b' + macro + r'\s*\(', text):
                problems.append(f"{path.name}: forbidden reflection macro '{macro}'")
    return problems


def main() -> int:
    problems: list[str] = []

    # 1. Pure core dirs must be clean.
    for d in CORE_DIRS:
        if d.is_dir():
            for f in sorted(d.rglob("*")):
                if f.suffix in {".h", ".cpp"}:
                    problems.extend(scan_file(f, core=True))

    # 2. Shell files: physics exception is explicit; other shells must not contain
    #    gameplay decisions (heuristic: no inline judge/parse bodies beyond forwarding).
    #    This is a soft check; strict logic-audit is manual review.
    src = ROOT / "Source/gewushanhe"
    for f in sorted(src.rglob("*")):
        if f.suffix not in {".h", ".cpp"}:
            continue
        if f.name in PHYSICS_EXCEPTIONS:
            continue
        # Any non-core source that includes GameFramework/Widgets is a shell (UI/GameMode),
        # allowed only under ui/ or as Subsystem/DataAsset (framework shell).
        # We only flag direct Actor inheritance outside the whitelist and ui/.
        text = f.read_text(encoding="utf-8", errors="replace")
        rel = f.relative_to(src).as_posix()
        if ": public AActor" in text and not rel.startswith("ui/") and f.name not in PHYSICS_EXCEPTIONS:
            problems.append(f"{rel}: unexpected AActor subclass outside physics exception")

    if problems:
        print("DECOUPLING GATE FAILED:")
        for p in problems:
            print("  -", p)
        return 1
    print(f"DECOUPLING GATE OK (core dirs checked: {[str(d.name) for d in CORE_DIRS if d.is_dir()]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
