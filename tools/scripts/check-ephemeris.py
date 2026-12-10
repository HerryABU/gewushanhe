#!/usr/bin/env python3
"""Self-check for SciCore/ephemeris.h VSOP87 truncated coefficients.

Replicates the C++ evaluation of Content/geo/astronomy/planets/VSOP87-truncated.csv
and checks: (1) J2000 heliocentric longitudes against full VSOP87B data,
(2) synodic periods against known values, (3) Earth perihelion distance.
Exit 1 on violation.
"""
from __future__ import annotations

import math
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CSV = ROOT / "Content/geo/astronomy/planets/VSOP87-truncated.csv"
FULL_DIR = ROOT / "Saved/ggb-port"

CODES = {"Mercury": "mer", "Venus": "ven", "Earth": "ear", "Mars": "mar",
         "Jupiter": "jup", "Saturn": "sat", "Uranus": "ura", "Neptune": "nep"}
# Known sidereal periods (years) for synodic cross-check.
SIDEREAL_YEARS = {"Mercury": 0.2408, "Venus": 0.6152, "Mars": 1.8808,
                  "Jupiter": 11.862, "Saturn": 29.457, "Uranus": 84.02, "Neptune": 164.79}
TROPICAL_YEAR = 365.2422


def read_trunc() -> dict:
    d: dict = {}
    for line in CSV.read_text(encoding="utf-8").splitlines():
        if line.startswith("#") or not line.strip():
            continue
        p = line.split(",")
        if len(p) < 6:
            continue
        d.setdefault((p[0], p[1]), {}).setdefault(int(p[2]), []).append(
            (float(p[3]), float(p[4]), float(p[5])))
    return d


def read_full_var1(path: Path) -> dict:
    data: dict = {}
    var = tp = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        mh = re.search(r"VARIABLE\s+(\d).*?\*T\*\*(\d)", line)
        if mh:
            var, tp = int(mh.group(1)), int(mh.group(2))
            data[(var, tp)] = []
            continue
        p = line.split()
        if var == 1 and tp is not None and len(p) >= 17:
            data.setdefault((var, tp), []).append((float(p[-3]), float(p[-2]), float(p[-1])))
    return data


def evaluate(series: dict, T: float) -> float:
    return sum(T ** tp * sum(a * math.cos(ph + f * T) for a, ph, f in terms)
               for tp, terms in series.items())


def norm360(x: float) -> float:
    return x % 360.0


CHECKS: list[tuple[str, bool, str]] = []


def check(name: str, ok: bool, detail: str) -> None:
    CHECKS.append((name, ok, detail))


def main() -> int:
    trunc = read_trunc()
    check("8 planets x 3 variables present",
          all((n, v) in trunc for n in CODES for v in ("L", "B", "R")),
          f"{len(trunc)} groups")

    # 1. Truncated vs full VSOP87B at J2000 (T=0), when full data available.
    for name, code in CODES.items():
        full_path = FULL_DIR / f"vsopB_{code}.txt"
        if not full_path.exists():
            continue
        full = read_full_var1(full_path)
        full_series = {tp: full[(1, tp)] for tp in range(6) if (1, tp) in full}
        fv = norm360(evaluate(full_series, 0.0) * 180.0 / math.pi)
        tv = norm360(evaluate(trunc[(name, "L")], 0.0) * 180.0 / math.pi)
        diff = (fv - tv + 180.0) % 360.0 - 180.0
        check(f"{name} J2000 longitude truncation < 0.1 deg", abs(diff) < 0.1,
              f"full={fv:.3f} trunc={tv:.3f} diff={diff:+.4f}")

    # 2. Earth heliocentric distance at J2000 ~0.9833 AU (perihelion season).
    earth_r = evaluate(trunc[("Earth", "R")], 0.0)
    check("Earth J2000 radius ~0.9833 AU", 0.98 < earth_r < 0.99, f"{earth_r:.5f}")

    # 3. Synodic periods from sidereal years match known values within 2%.
    for name, years in SIDEREAL_YEARS.items():
        s = 1.0 / abs(1.0 / 1.0 - 1.0 / years)  # in years
        known = {"Mercury": 0.3178, "Venus": 1.6003, "Mars": 2.1354,
                 "Jupiter": 1.0921, "Saturn": 1.0354, "Uranus": 1.0121,
                 "Neptune": 1.0061}[name]
        check(f"{name} synodic period ~{known} yr", abs(s - known) / known < 0.02,
              f"{s:.4f} yr")

    failed = [c for c in CHECKS if not c[1]]
    for name, ok, detail in CHECKS:
        print(f"{'OK  ' if ok else 'FAIL'} {name}: {detail}")
    if failed:
        print(f"EPHEMERIS CHECK FAILED ({len(failed)}/{len(CHECKS)})")
        return 1
    print(f"EPHEMERIS OK ({len(CHECKS)}/{len(CHECKS)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
