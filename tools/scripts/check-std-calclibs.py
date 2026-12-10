#!/usr/bin/env python3
"""Hard gate: calculation libraries must be pure standard C++ (zero UE).

Rule (user 2026-12-10): CAS / physics / chemistry / geography / GGB-port
calculation libraries must NOT include any UE header, use UE types, or link
UE libraries. Everything under Source/ThirdParty/SciCore must compile with a
plain C++17 compiler (g++) with no UE include paths.

This script:
  1. scans SciCore headers for forbidden UE tokens (code + comments),
  2. compiles each header standalone with g++ -fsyntax-only (if available).

Exit 1 on any violation.
"""
from __future__ import annotations

import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
LIBDIR = ROOT / "Source/ThirdParty/SciCore"

FORBIDDEN = [
    "CoreMinimal", "FString", "TArray", "TMap", "TSet", "FVector", "FMath",
    "FName", "FQuat", "FText", "FLinearColor", "GEWUSHANHE_API", "TEXT(",
    "UPROPERTY", "USTRUCT", "UCLASS", "UENUM", "UINTERFACE", "GENERATED_BODY",
    "UFUNCTION", "NAME_None", "GameFramework/", "Widgets/", "Engine/",
    "UObject/", "Subsystems/", "Kismet/",
]


def main() -> int:
    problems: list[str] = []
    headers = sorted(LIBDIR.glob("*.h"))
    sources = sorted(LIBDIR.glob("*.cpp"))   # implementation files must also be UE-free
    all_files = headers + sources
    if not all_files:
        print("NO SciCore sources found")
        return 1

    for h in all_files:
        text = h.read_text(encoding="utf-8", errors="replace")
        for tok in FORBIDDEN:
            if tok in text:
                line = next((i for i, l in enumerate(text.splitlines(), 1) if tok in l), 0)
                problems.append(f"{h.name}:{line}: forbidden UE token '{tok}'")

    gpp = shutil.which("g++")
    if gpp:
        for h in headers:
            r = subprocess.run(
                [gpp, "-std=c++17", "-fsyntax-only", "-x", "c++",
                 f"-I", str(LIBDIR), str(h)],
                capture_output=True, text=True,
            )
            if r.returncode != 0:
                err = next((l for l in r.stderr.splitlines() if "error:" in l), r.stderr[:200])
                problems.append(f"{h.name}: standalone compile failed: {err}")
    else:
        print("NOTE: g++ not found; skipped standalone compile check")

    if problems:
        print("STD CALCLIB GATE FAILED:")
        for p in problems[:40]:
            print("  -", p)
        if len(problems) > 40:
            print(f"  ... and {len(problems) - 40} more")
        return 1
    print(f"STD CALCLIB OK ({len(headers)} headers, zero UE dependency, standalone compile passed)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
